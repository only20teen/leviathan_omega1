/*
 * LEVIATHAN OMEGA — NETWORK TRANSPORT VTABLE
 * Pluggable per-protocol transport contract, layered on top of the
 * primitives declared in network.h (net_dial_tcp / net_send_framed /
 * net_tls_handshake / ...).
 *
 * Each transport (nym, lokinet, i2p, ...) implements this struct and
 * registers itself via transport_registry.c. The router walks the
 * registry (net_transport_count / net_transport_at) and dispatches via
 * this vtable, so adding a protocol is one new file + one registry
 * line — no core edits required.
 *
 * Per-protocol transport files in transports/<name>.c are intentionally
 * thin: they wrap the shared SOCKS5 / TLS / framing helpers in
 * transports.c to assemble a Transport whose ops honour this vtable.
 */

#ifndef LV_TRANSPORT_H
#define LV_TRANSPORT_H

#include "../include/leviathan.h"
#include "../include/network.h"   /* NetCap / NetState / NetMsg / NetPeer */

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════ TRANSPORT VTABLE ═══════ */
struct Transport {
    Protocol        proto;             /* enum from leviathan.h             */
    const char     *name;             /* "nym", "lokinet", ...             */
    u32             caps;             /* bitmask of NET_CAP_* flags        */

    int           (*init)    (void);              /* global            */
    int           (*probe)   (void);              /* reachability ping */
    void          (*shutdown)(void);

    /* Open a half-duplex exchange with the endpoint (DGA'd if ep.host==NULL).
     * Sends framed NetMsg frames and may receive an ACK/auth reply.
     * Returns >0 bytes walked into reply; 0 on hard fail.
     * Caller owns reply buffer & frees it. */
    int           (*exchange)(const NetEndpoint *ep, const NetMsg *out,
                              u8 *reply, u32 reply_cap);

    /* Stream-mode optional ops. Transports that only do datagram may
     * leave both NULL — the router will then use exchange() above. */
    int           (*send)    (SOCKET s, const u8 *data, u32 len);
    int           (*recv)    (SOCKET s, u8 *out, u32 cap);
    SOCKET        (*dial)    (const NetEndpoint *ep);

    /* Capability hints used by the router — already partially covered
     * by `caps` but kept separate for backwards ease-of-migration. */
    NetState       state;             /* tracked by pool, exposed here    */
    int            reliability;       /* 0-100, higher = tried first       */
    u32            max_payload;       /* per-call cap, 0 = NET_MAX_MSG    */
};

/* ═══════ REGISTRY ═══════
 * Provided by transports/transport_registry.c. The router tends the
 * reliability ordering at runtime; the static array is the boot order. */
int                       net_transport_count(void);
const struct Transport   *net_transport_at   (u32 idx);
const struct Transport   *net_transport_get  (Protocol p);
const struct Transport   *net_transport_pick  (u32 require_caps,
                                                int min_reliability);
void                      net_shutdown_all    (void);
u32                       net_alive_mask      (void);

/* Per-transport symbol exports (defined in transports/<name>.c) — each
 * file exposes a top-level `const struct Transport lv_transport_<name>`
 * that the registry references by name (no function-call dance). */
extern const struct Transport lv_transport_nym;
extern const struct Transport lv_transport_lokinet;
extern const struct Transport lv_transport_veilid;
extern const struct Transport lv_transport_i2p;
extern const struct Transport lv_transport_gnunet;
extern const struct Transport lv_transport_websocket_tls;
extern const struct Transport lv_transport_grpc;
extern const struct Transport lv_transport_quic;
extern const struct Transport lv_transport_wireguard;
extern const struct Transport lv_transport_matrix;
extern const struct Transport lv_transport_telegram;
extern const struct Transport lv_transport_ipfs;
extern const struct Transport lv_transport_deaddrop;

/* Default vtable helpers (transports/transport_default.c) — wrap the
 * shared transports.c primitives (net_dial_tcp / net_send_framed /
 * net_tls_handshake) so each per-protocol file can stay small. */
int  lv_transport_default_init     (void);
int  lv_transport_default_probe    (void);
void lv_transport_default_shutdown (void);
int  lv_transport_default_exchange (const NetEndpoint *ep,
                                    const NetMsg *out,
                                    u8 *reply, u32 reply_cap);
int  lv_transport_default_send     (SOCKET s, const u8 *data, u32 len);
int  lv_transport_default_recv     (SOCKET s, u8 *out, u32 cap);
SOCKET lv_transport_default_dial   (const NetEndpoint *ep);

#ifdef __cplusplus
}
#endif

#endif /* LV_TRANSPORT_H */
