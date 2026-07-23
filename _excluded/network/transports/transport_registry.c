/*
 * LEVIATHAN — TRANSPORT REGISTRY
 *
 * Single point of registration for all pluggable transports. Adding a
 * new protocol is a one-line addition here (and a new transports/<name>.c
 * that exposes a `struct Transport` via `lv_transport_<name>()`).
 *
 * Exposes the contract declared in include/network.h:
 *   net_transport_count, net_transport_at, net_transport_get,
 *   net_transport_pick, net_shutdown_all, net_alive_mask
 */

#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

static const struct Transport *const s_transports[] = {
    &lv_transport_quic,
    &lv_transport_websocket_tls,
    &lv_transport_grpc,
    &lv_transport_nym,
    &lv_transport_veilid,
    &lv_transport_lokinet,
    &lv_transport_i2p,
    &lv_transport_gnunet,
    &lv_transport_wireguard,
    &lv_transport_matrix,
    &lv_transport_telegram,
    &lv_transport_ipfs,
    &lv_transport_deaddrop,
};

static u32 s_count = (u32)(sizeof(s_transports) / sizeof(s_transports[0]));
static u32 s_alive_mask;   /* bit p = transport p reachable */

int net_transport_count(void)
{
    return (int)s_count;
}

const struct Transport *net_transport_at(u32 idx)
{
    if (idx >= s_count) return NULL;
    return s_transports[idx];
}

const struct Transport *net_transport_get(Protocol p)
{
    u32 i;
    for (i = 0; i < s_count; i++)
        if (s_transports[i] && s_transports[i]->proto == p)
            return s_transports[i];
    return NULL;
}

const struct Transport *net_transport_pick(u32 require_caps,
                                          int min_reliability)
{
    const struct Transport *best = NULL;
    u32 i;
    for (i = 0; i < s_count; i++) {
        const struct Transport *t = s_transports[i];
        if (!t) continue;
        if ((t->caps & require_caps) != require_caps) continue;
        if (t->reliability < min_reliability) continue;
        if (!best || t->reliability > best->reliability) best = t;
    }
    return best;
}

u32 net_alive_mask(void)
{
    return s_alive_mask;
}

void net_shutdown_all(void)
{
    u32 i;
    for (i = 0; i < s_count; i++) {
        const struct Transport *t = s_transports[i];
        if (t && t->shutdown) t->shutdown();
        s_alive_mask &= ~(1u << i);
    }
}

/* Set/clear liveness from probe results; router calls this. */
void net_transport_set_alive(u32 idx, int alive)
{
    if (idx >= s_count) return;
    if (alive) s_alive_mask |=  (1u << idx);
    else       s_alive_mask &= ~(1u << idx);
}
