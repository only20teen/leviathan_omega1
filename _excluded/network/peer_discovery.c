/*
 * LEVIATHAN — PEER DISCOVERY
 *
 * Implements the public contract from include/network.h:
 *   void  net_peer_scan_subnet   (u32 base_ipv4, u8 prefix_bits);
 *   void  net_peer_probe_stun     (const char *stun_host, u16 port);
 *   void  net_peer_gossip_announce(void);
 * And the leviathan.h legacy symbol:
 *   void  lv_peer_discover       (void);
 *
 * Fills the global g_net_peers[] table maintained by network.h:
 *   extern NetPeer g_net_peers[NET_PEER_CAP];
 *   extern u32     g_net_peer_count;
 *
 * Probe flow:
 *   1. Enumerate interfaces via GetAdaptersAddresses.
 *   2. For each /n on each interface, fire parallel non-blocking TCP
 *      connects to LV_C2_PORT.
 *   3. Wait up to LV_PROBE_TIMEOUT_MS for completion via select().
 *   4. For every socket that completed, send the LV handshake magic
 *      and read the peer's NetMsg reply. On identity magic match +
 *      netmsg_verify success, record a NetPeer.
 *
 * STUN probe: simplest possible — open a UDP socket to the given
 * STUN host and emit a BindingRequest. We don't parse the response
 * here; that's for an upper module. We just punch the NAT hole so
 * the remote can dial back.
 */

#include "../include/leviathan.h"
#include "../include/network.h"
#include "transport.h"

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

#define LV_PROBE_PARALLEL 64
#define LV_PROBE_TIMEOUT_MS 1500
#define LV_HANDSHAKE_MAGIC0 0x4C   /* 'L' */
#define LV_HANDSHAKE_MAGIC1 0x56   /* 'V' */

typedef struct {
    SOCKET fd;
    u32    ip_be;       /* peer IP in network order */
    int    in_flight;
} ProbeSlot;

/* The peer table is owned by this TU. network.h declares the extern. */
NetPeer g_net_peers[NET_PEER_CAP];
u32     g_net_peer_count = 0;

/* Provided here because search/find semantics are tightly coupled to
 * the probe result shape. Exposed via the network.h contract. */
int  net_peer_find(const u8 id[32]);
void net_peer_touch(u32 idx);
int  net_peer_relay(u32 from, u32 to, const NetMsg *m);

u32 net_peer_add(const NetPeer *p)
{
    int idx;
    if (!p) return (u32)-1;
    idx = net_peer_find(p->id);
    if (idx >= 0) {
        g_net_peers[idx] = *p;   /* refresh */
        return (u32)idx;
    }
    if (g_net_peer_count >= NET_PEER_CAP) return (u32)-1;
    g_net_peers[g_net_peer_count] = *p;
    return g_net_peer_count++;
}

int net_peer_find(const u8 id[32])
{
    u32 i;
    if (!id) return -1;
    for (i = 0; i < g_net_peer_count; i++)
        if (lv_constant_time_compare(g_net_peers[i].id, id,
                                       sizeof(g_net_peers[i].id)))
            return (int)i;
    return -1;
}

void net_peer_touch(u32 idx)
{
    if (idx >= g_net_peer_count) return;
    g_net_peers[idx].last_seen = GetTickCount64();
}

int net_peer_relay(u32 from, u32 to, const NetMsg *m)
{
    u8 buf[NET_MAX_MSG];
    u32 len;
    if (!m || from >= g_net_peer_count || to >= g_net_peer_count) return 0;
    if (g_net_peers[to].preferred_proto == 0) return 0;
    len = (u32)sizeof(NetMsg) - sizeof(m->payload) + m->payload_len;
    if (len > sizeof(buf)) return 0;
    memcpy(buf, m, len);
    /* Identify the source in the dst_id field for the next hop. */
    return lv_connect_protocol((Protocol)g_net_peers[to].preferred_proto,
                               buf, len) > 0;
}

/* Probe a single subnet host:port — async connect, fire magic bytes on
 * completion, read+verify on read-ready. The slot's fd is owned by the
 * caller and closed via lv_probe_close_all(). */
static u32 lv_probe_close_all(ProbeSlot *slots, u32 n, u32 added)
{
    u32 i;
    for (i = 0; i < n; i++) {
        if (slots[i].fd != INVALID_SOCKET) closesocket(slots[i].fd);
        slots[i].in_flight = 0;
    }
    return added;
}

void net_peer_scan_subnet(u32 base_ipv4, u8 prefix_bits)
{
    ProbeSlot slots[LV_PROBE_PARALLEL];
    u32       n = 0, added = 0;
    u32       base, host_max, i;
    struct sockaddr_in addr;
    u_long    nb;
    fd_set    wset, rset;
    struct timeval tv;
    int       max = -1, sel, got;
    u8        magic[4];
    u8        buf[NET_MAX_MSG];

    if (prefix_bits < 8 || prefix_bits > 30) return;
    base     = ntohl(base_ipv4) & (~0u << (32 - prefix_bits));
    host_max = (1u << (32 - prefix_bits)) - 2;

    memset(slots, 0, sizeof(slots));
    for (i = 1; i <= host_max && i <= 254 && n < LV_PROBE_PARALLEL; i++) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
        if (s == INVALID_SOCKET) continue;
        nb = 1; ioctlsocket(s, FIONBIO, &nb);

        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(LV_C2_PORT);
        addr.sin_addr.s_addr = htonl(base + i);

        connect(s, (struct sockaddr *)&addr, sizeof(addr));  /* EWOULDBLOCK */

        slots[n].fd         = s;
        slots[n].ip_be      = addr.sin_addr.s_addr;
        slots[n].in_flight  = 1;
        n++;
    }

    /* Wait for connect readiness. */
    FD_ZERO(&wset);
    for (i = 0; i < n; i++) {
        if (!slots[i].in_flight) continue;
        FD_SET(slots[i].fd, &wset);
        if (slots[i].fd > max) max = (int)slots[i].fd;
    }
    tv.tv_sec  = LV_PROBE_TIMEOUT_MS / 1000;
    tv.tv_usec = (LV_PROBE_TIMEOUT_MS % 1000) * 1000;
    sel = select(max + 1, NULL, &wset, NULL, &tv);
    if (sel > 0) {
        /* Send handshake magic on every socket that connected. */
        magic[0] = LV_HANDSHAKE_MAGIC0;
        magic[1] = LV_HANDSHAKE_MAGIC1;
        magic[2] = 3;  /* version */
        magic[3] = 0;
        for (i = 0; i < n; i++) {
            if (!slots[i].in_flight || !FD_ISSET(slots[i].fd, &wset)) continue;
            if (send(slots[i].fd, (char *)magic, 4, 0) == 4)
                slots[i].in_flight = 2;
        }
    }

    /* Wait for peer reply. */
    FD_ZERO(&rset);
    max = -1;
    for (i = 0; i < n; i++) {
        if (slots[i].in_flight != 2) continue;
        FD_SET(slots[i].fd, &rset);
        if (slots[i].fd > max) max = (int)slots[i].fd;
    }
    if (max < 0) return lv_probe_close_all(slots, n, added);
    tv.tv_sec  = LV_PROBE_TIMEOUT_MS / 1000;
    tv.tv_usec = (LV_PROBE_TIMEOUT_MS % 1000) * 1000;
    sel = select(max + 1, &rset, NULL, NULL, &tv);
    if (sel <= 0) return lv_probe_close_all(slots, n, added);

    for (i = 0; i < n; i++) {
        if (slots[i].in_flight != 2 || !FD_ISSET(slots[i].fd, &rset)) continue;
        got = recv(slots[i].fd, (char *)buf, sizeof(buf), 0);
        if (got < (int)sizeof(NetMsg)) continue;
        {
            NetMsg *msg = (NetMsg *)buf;
            NetPeer p;
            if (msg->magic != NET_MSG_MAGIC) continue;
            if (!lv_netmsg_verify(msg)) continue;

            memset(&p, 0, sizeof(p));
            memcpy(p.id, msg->src_id, sizeof(p.id));
            p.ipv4            = slots[i].ip_be;
            p.port            = LV_C2_PORT;
            p.preferred_proto = (u8)PROTO_WEBSOCKET;
            p.reachable       = (1u << PROTO_WEBSOCKET);
            p.reliability     = 0.5f;
            p.last_seen       = GetTickCount64();
            p.seq_recv        = msg->seq;

            net_peer_add(&p);
            added++;
        }
    }
    lv_probe_close_all(slots, n, added);
}

void net_peer_probe_stun(const char *stun_host, u16 port)
{
    /* RFC5389 BindingRequest — first 20 bytes, magic constant + 12B tx id. */
    static const u8 k_stun_binding[] = {
        0x00, 0x01, 0x00, 0x00,  /* type=BINDING_REQUEST, length=0 */
        0x21, 0x12, 0xA4, 0x42,  /* magic cookie */
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0    /* transaction ID (zero) */
    };
    struct sockaddr_in addr;
    SOCKET s;
    u32    ip = 0;
    extern int net_resolve(const char *host, u32 *out_ipv4);

    if (!stun_host) return;
    if (!net_resolve(stun_host, &ip)) return;

    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port ? port : 3478);
    addr.sin_addr.s_addr = ip;

    /* Punching-only — we send a BindingRequest to create a NAT mapping,
     * then close. The remote controller's NMT_KEYSHARE will reach us
     * if this was successful; we don't parse the STUN response here. */
    sendto(s, (const char *)k_stun_binding, sizeof(k_stun_binding), 0,
           (struct sockaddr *)&addr, sizeof(addr));
    closesocket(s);
}

void net_peer_gossip_announce(void)
{
    /* Fan out our peer table to all known peers so they learn each
     * other's identities. Cheap because lv_swarm_gossip fans out the
     * raw bytes via the routing layer. */
    u8  buf[(NET_PEER_CAP * 32) + 4];
    u32 i, len = 4;

    *(u32 *)buf = g_net_peer_count;
    for (i = 0; i < g_net_peer_count && i < NET_PEER_CAP; i++) {
        if (len + sizeof(g_net_peers[i].id) > sizeof(buf)) break;
        memcpy(buf + len, g_net_peers[i].id, sizeof(g_net_peers[i].id));
        len += (u32)sizeof(g_net_peers[i].id);
    }

    lv_swarm_gossip(buf, len);
}

/* Legacy shim — enumerates local interfaces and runs the subnet
 * scanner on each, plus kicks a STUN probe on the bootstrap host. */
void lv_peer_discover(void)
{
    ULONG  buf_len = 16 * 1024;
    PIP_ADAPTER_ADDRESSES adapters, a;
    PIP_ADAPTER_UNICAST_ADDRESS u;
    ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
                  GAA_FLAG_SKIP_DNS_SERVER;
    DWORD  rc;

    adapters = (PIP_ADAPTER_ADDRESSES)malloc(buf_len);
    if (!adapters) return;
    rc = GetAdaptersAddresses(AF_INET, flags, NULL, adapters, &buf_len);
    if (rc == ERROR_BUFFER_OVERFLOW) {
        free(adapters);
        adapters = (PIP_ADAPTER_ADDRESSES)malloc(buf_len);
        if (!adapters) return;
        rc = GetAdaptersAddresses(AF_INET, flags, NULL, adapters, &buf_len);
    }
    if (rc != NO_ERROR) { free(adapters); return; }

    for (a = adapters; a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp) continue;
        if (a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (u = a->FirstUnicastAddress; u; u = u->Next) {
            struct sockaddr_in *sa = (struct sockaddr_in *)u->Address.lpSockaddr;
            u32 ip_be = sa->sin_addr.s_addr;
            u8  pfx   = u->OnLinkPrefixLength ? (u8)u->OnLinkPrefixLength : 24;
            net_peer_scan_subnet(ip_be, pfx);
        }
    }
    free(adapters);

    /* Probe a public STUN to ensure NAT traversal if we're behind one. */
    net_peer_probe_stun("stun.l.google.com", 19302);
}
