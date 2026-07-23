/*
 * LEVIATHAN Ω — NETWORK ENGINE
 * Unified multi-transport C2 stack.
 *
 * Every protocol client (Nym, LokiNet, Veilid, I2P, GNUnet, gRPC, QUIC,
 * WebSocket+TLS, WireGuard, Matrix, Telegram, IPFS, Deaddrop) plugs into
 * a single Transport vtable defined in transport.h. The router
 * (net_main.c) walks the registry, picks the best available transport
 * by reliability + reachability, and ships NetMsg envelopes. Each
 * envelope carries a post-quantum-encrypted payload plus a per-
 * transport framing header.
 *
 * Stego channels (DNS TXT / HTTP headers / ICMP / TCP timing / images /
 * video) live in stego/, not here — they are last-resort fallbacks and
 * are exposed to the router via the same Transport vtable.
 *
 * This header is the ONLY place the NetMsg envelope, peer table,
 * channel pool, outbound queue, and Signal-style ratchet are declared.
 * The Transport vtable itself lives in transport.h to break the include
 * cycle (transport.h references NetMsg/NetCap/NetState from here).
 */
#ifndef NETWORK_H
#define NETWORK_H

#include "leviathan.h"

/* ═══════════════════════════════════════════════════════════
 * TRANSPORT STATE
 * ═══════════════════════════════════════════════════════════ */
typedef enum {
    NET_DOWN     = 0,    /* unreachable / not initialised                 */
    NET_PROBING  = 1,    /* handshake in flight                           */
    NET_UP       = 2,    /* ready to send/recv                             */
    NET_THROTTLE = 3,    /* rate-limited by remote; backoff                */
    NET_BANNED   = 4     /* remote signalled block; do not retry for 1h  */
} NetState;

/* Reachability bitmap reported by transport health checks. */
typedef enum {
    NET_CAP_NONE     = 0,
    NET_CAP_STREAM   = 1 << 0,   /* TCP-like byte stream              */
    NET_CAP_DGRAM    = 1 << 1,   /* datagram (UDP/QUIC)               */
    NET_CAP_ANON     = 1 << 2,   /* anonymity mixnet                 */
    NET_CAP_TLS      = 1 << 3,   /* encryption built into transport  */
    NET_CAP_PQM     = 1 << 4,   /* PQ-keyed end-to-end (Kyber)      */
    NET_CAP_LOW_LAT = 1 << 5,    /* <250 ms RTT                       */
    NET_CAP_BCAST   = 1 << 6     /* supports broadcast/gossip         */
} NetCap;

/* ═══════════════════════════════════════════════════════════
 * MESSAGE ENVELOPE
 * ═══════════════════════════════════════════════════════════ */
#define NET_MSG_MAGIC   0x4E455456   /* 'NETV' — protocol version 1 */
#define NET_MAX_MSG     0x10000       /* 64 KiB hard cap               */
#define NET_MAX_HDR     64
#define NET_MAX_PEERS   512

typedef struct {
    u32  magic;            /* NET_MSG_MAGIC                                  */
    u16  version;          /* 1                                              */
    u16  type;             /* command family (see NetMsgType)                */
    u8   src_id[32];       /* sender node identity (SHA3-256 of pubkey)     */
    u8   dst_id[32];       /* 0 = any node; rendezvous broadcast otherwise   */
    u8   sig[64];          /* Ed25519-style (here Dilithium-5 tossed; we use
                               first 64B of a SHA3-512 over (hdr||payload)) */
    u32  payload_len;      /* in bytes                                       */
    u32  seq;              /* monotonic per-sender sequence number          */
    u64  ts;               /* GetTickCount64 * 1000 + boot                 */
    u16  flags;            /* see NetMsgFlag                                */
    u16  reserved;
    u8   payload[NET_MAX_MSG - NET_MAX_HDR];
} NetMsg;

/* NetMsg.type */
typedef enum {
    NMT_NONE        = 0,
    NMT_BEACON      = 1,    /* periodic presence announcement                */
    NMT_CMD         = 2,    /* operator-issued task                           */
    NMT_ACK         = 3,    /* per-seq acknowledgement                       */
    NMT_GOSSIP      = 4,    /* swarm knowledge broadcast                      */
    NMT_KEYSHARE    = 5,    /* PQ pubkey exchange (Kyber/Dilithium)          */
    NMT_PEERLIST    = 6,    /* compressed peer table                          */
    NMT_HEARTBEAT   = 7,    /* keepalive                                       */
    NMT_FILE_CHUNK  = 8,    /* chunked exfil/reception                         */
    NMT_RELAY       = 9,    /* forward-on request (mesh routing)             */
    NMT_CHANNEL_RESET= 10,  /* transport-level restart                          */
    NMT_NODE_ASCEND = 11    /* dying node broadcasting its knowledge            */
} NetMsgType;

/* NetMsg.flags */
#define NET_FLAG_RELIABLE   0x0001   /* request per-transport ack    */
#define NET_FLAG_BROADCAST  0x0002   /* flood to all peers            */
#define NET_FLAG_COMPRESSED 0x0004   /* payload is zstd-compressed    */
#define NET_FLAG_FRAG_LAST  0x0008   /* final fragment of a chain     */
#define NET_FLAG_PRIORITY   0x0010   /* head-of-queue bump            */
#define NET_FLAG_STEGO      0x0020   /* sent via a stego channel      */

/* ═══════════════════════════════════════════════════════════
 * TRANSPORT REGISTRY ACCESSORS (router-only)
 * The Transport struct and its vtable live in transport.h.
 * ═══════════════════════════════════════════════════════════ */
struct Transport;
int              net_transport_count(void);
const struct Transport *net_transport_at(u32 idx);
const struct Transport *net_transport_pick(u32 require_caps,
                                            int min_reliability);
u32              net_alive_mask(void);
void             net_shutdown_all(void);

/* ═══════════════════════════════════════════════════════════
 * SHARED SOCKS5 / TLS / DIAL HELPERS
 * Implemented in transports.c — usable by every transports/<name>.c.
 * ═══════════════════════════════════════════════════════════ */
typedef struct {
    const char *host;
    u16         port;
    u32         timeout_ms;
} NetEndpoint;

/* blocking TCP dial. Returns SOCKET (INVALID_SOCKET on fail). */
SOCKET net_dial_tcp            (const NetEndpoint *ep);

/* block-and-SOCKS5-wrap an existing or freshly-opened socket. */
int   net_socks5_wrap         (SOCKET s, const char *target_host,
                               u16 target_port, const char *auth_user,
                               const char *auth_pass);

/* framed stream send — length-prefixed [u32 LE][bytes]. */
int   net_send_framed          (SOCKET s, const u8 *data, u32 len);

/* framed stream recv — caller supplies `out` buffer & cap. */
int   net_recv_framed          (SOCKET s, u8 *out, u32 cap, u32 *out_len);

/* minimally safe SChannel-side TLS handshake. Checks chain against
 * the system store; pinning via `expected_sha256` may be NULL. */
int   net_tls_handshake        (SOCKET s, const char *sni,
                               const u8 *expected_sha256, /*[32] or NULL*/
                               void **out_ctx);
void  net_tls_close            (void *tls_ctx);
int   net_tls_send             (void *tls_ctx, const u8 *data, u32 len);
int   net_tls_recv             (void *tls_ctx, u8 *out, u32 cap);

/* resolve + dial helper — uses gethostbyname with ROTERR fallback. */
int   net_resolve              (const char *host, u32 *out_ipv4);

/* constant-time byte compare — wraps lv_constant_time_compare. */
int   net_ctc                  (const u8 *a, const u8 *b, u32 len);

/* ═══════════════════════════════════════════════════════════
 * CHANNEL POOL
 *
 * One warm socket per Protocol. The pool owns the storage and the
 * accessor functions (declared in pool.c, here in network.h); the
 * router grabs a channel via net_pool_acquire, runs lv_send/recv on
 * the channel's socket, and releases it via net_pool_release. A
 * channel that errors out is closed by net_pool_acquire on next use.
 *
 * Threading: single-threaded today, no locks.
 * ═══════════════════════════════════════════════════════════ */
typedef struct {
    SOCKET  sock;
    void   *tls_ctx;      /* SChannel handle or NULL                       */
    u64     established;  /* GetTickCount64 when first dialled             */
    u64     last_recv;    /* idle timer — re-dial after NET_POOL_TTL_MS     */
    u32     msgs_in;
    u32     msgs_out;
    u8      proto;         /* mirrors Protocol enum value                   */
} NetChannel;

#define NET_POOL_SIZE 16
extern NetChannel g_net_pool[NET_POOL_SIZE];
extern u32       g_net_pool_count;

int   net_pool_acquire  (Protocol p, NetChannel **out);
void  net_pool_release  (NetChannel *ch);
void  net_pool_close_all(void);

/* ═══════════════════════════════════════════════════════════
 * PEER POOL
 * Stores remote node identities and their preferred transports.
 * ═══════════════════════════════════════════════════════════ */
typedef struct {
    u8       id[32];             /* SHA3-256 of node pubkey              */
    u32      ipv4;              /* 0 = unknown                          */
    u16      port;
    u8       preferred_proto;   /* Protocol enum value (0 = none)        */
    u8       reachable;         /* bitmask: bit p = transport p works     */
    float    reliability;        /* rolling EWMA of send success           */
    u64      last_seen;
    u32      seq_recv;          /* highest seq observed from this peer    */
    u8       pub_key[KYBER_PUBLICKEYBYTES];   /* for re-key flow        */
} NetPeer;

#define NET_PEER_CAP 1024
extern NetPeer g_net_peers[NET_PEER_CAP];
extern u32     g_net_peer_count;

u32  net_peer_add  (const NetPeer *p);
int  net_peer_find  (const u8 id[32]);              /* returns -1 if absent */
void net_peer_touch (u32 idx);
int  net_peer_relay (u32 from, u32 to, const NetMsg *m);

/* ═══════════════════════════════════════════════════════════
 * OUTBOUND QUEUE
 * Persistent queue for unreliable transports — retransmit on
 * channel recovery.
 * ═══════════════════════════════════════════════════════════ */
#define NET_OQ_CAP 256
typedef struct {
    NetMsg  msg;
    u64     queued_at;
    u32     attempts;
} NetOQEntry;
extern NetOQEntry g_net_oq[NET_OQ_CAP];
extern u32        g_net_oq_count;

int  net_oq_push     (const NetMsg *m);
int  net_oq_pop      (NetMsg *out);     /* FIFO for now; future: P/Q    */
void net_oq_drop     (u32 seq);
void net_oq_drain    (void);

/* ═══════════════════════════════════════════════════════════
 * LEVIATHAN.H CONTRACT
 * These signatures must match leviathan.h; net_main.c owns them.
 * ═══════════════════════════════════════════════════════════ */
void    lv_net_init          (void);
void    lv_dga_generate      (char *domain, u32 max_len);
int     lv_c2_send           (u8 *data, u32 len);
int     lv_c2_recv           (u8 **data, u32 *len);
void    lv_beacon            (void);
int     lv_connect_protocol  (Protocol proto, u8 *data, u32 len);
void    lv_peer_discover     (void);
void    lv_swarm_gossip      (u8 *data, u32 len);

/* ═══════════════════════════════════════════════════════════
 * PEER DISCOVERY (peer_discovery.c)
 * ═══════════════════════════════════════════════════════════ */
void  net_peer_scan_subnet   (u32 base_ipv4, u8 prefix_bits);
void  net_peer_probe_stun     (const char *stun_host, u16 port);
void  net_peer_gossip_announce(void);

/* ═══════════════════════════════════════════════════════════
 * SIGNAL-STYLE RATCHET (crypto/signal_ratchet.c)
 *
 * The ratchet sits on top of the PQ session key the crypto module
 * negotiates. Forward secrecy + post-compromise security per peer.
 * Implemented as an HMAC-SHA3-256 double ratchet — see
 * crypto/signal_ratchet.c.
 * ═══════════════════════════════════════════════════════════ */
#define LV_RATCHET_MSG_KEY    32
#define LV_RATCHET_CHAIN_KEY  32
#define LV_RATCHET_ROOT_KEY   32

void lv_ratchet_init     (const u8 *root_key, u32 klen);
int  lv_ratchet_send_key (u8 *out_key);
int  lv_ratchet_recv_key (u32 their_nr, u8 *out_key);
void lv_ratchet_step     (void);

/* ═══════════════════════════════════════════════════════════
 * OBSERVABILITY
 * ═══════════════════════════════════════════════════════════ */
void  net_status_report  (void);

#endif /* NETWORK_H */
