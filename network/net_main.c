/*
 * LEVIATHAN — NETWORK ENGINE ENTRY
 *
 * Reduced to init + shutdown. All routing, beacon, gossip, probe and
 * DGA logic now lives in dedicated files (see network/transport.h for
 * the contract):
 *
 *   dga.c             — canonical DGA  (was duplicated in net_main.c)
 *   bootstrap.c       — single source of bootstrap node fallback list
 *   handshake.c       — NetMsg envelope build/verify (replaces the
 *                       old ad-hoc magic-byte handshake)
 *   router.c          — lv_c2_send / lv_c2_recv / lv_connect_protocol
 *   beacon.c          — lv_beacon
 *   gossip.c          — lv_swarm_gossip (FIXED: addresses g_net_peers)
 *   peer_discovery.c  — lv_peer_discover + net_peer_scan_subnet etc.
 *   pool.c            — g_net_pool[NET_POOL_SIZE] + net_pool_*
 *   oq.c              — g_net_oq[NET_OQ_CAP] + net_oq_*
 *   transports.c      — shared dial/TLS/SOCKS5/framing primitives
 *   transports/        — per-protocol Transport vtable impls
 *   crypto/signal_ratchet.c — ratchet_init / ratchet_encrypt / decrypt
 *
 * c2_router.c was deleted — its lv_c2_send collided with net_main.c's
 * definition and was the wrong abstraction boundary. The router in
 * router.c is the canonical replacement.
 */

#include "../include/leviathan.h"
#include "../include/network.h"

void lv_net_init(void)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    /* g_state.* — the per-process peer/cache state */
    memset(g_state.peers, 0, sizeof(g_state.peers));
    g_state.peer_count    = 0;
    g_state.last_beacon   = 0;
    g_state.beacon_count  = 0;

    /* network.h contract — pool + peer table + outbound queue */
    g_net_pool_count = 0;
    g_net_peer_count = 0;
    g_net_oq_count   = 0;
}

void lv_net_shutdown(void)
{
    net_shutdown_all();
    net_pool_close_all();
    net_oq_drain();
    WSACleanup();
}
