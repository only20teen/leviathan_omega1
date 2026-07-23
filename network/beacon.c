/*
 * LEVIATHAN — BEACON
 *
 * Heartbeat payload sent every LV_BEACON_INTERVAL to announce
 * existence and operating envelope to the operator-side controller.
 * Extracted from net_main.c so the router's C file owns only routing.
 *
 * Beacon payload (18 bytes pre-signature) is encrypted with the PQ
 * session key by the router's lv_c2_send path, then wrapped in a
 * signed NetMsg envelope (NMT_BEACON) inside handshake.c.
 */

#include "../include/leviathan.h"
#include "../include/network.h"

extern int lv_c2_send(u8 *data, u32 len);

void lv_beacon(void)
{
    u8  beacon[256];
    u8  sig[DILITHIUM_SIGBYTES];
    u32 siglen = 0, total;
    u64 now;

    now = GetTickCount64();
    memcpy(beacon, &g_state.node_id, 4);
    memcpy(beacon + 4, &now, 8);
    beacon[12] = (u8)g_state.mode;
    beacon[13] = (u8)(g_state.threat_level * 255);
    memcpy(beacon + 14, &g_state.infection_count, 4);

    /* The Dilithium signature is bound to the beacon payload;
     * netmsg_build then signs the whole envelope again with SHA3-512
     * for transport integrity. Operator side verifies both. */
    lv_crypto_sign(beacon, 18, sig, &siglen);
    total = 18 + siglen;
    if (total > sizeof(beacon)) total = sizeof(beacon);
    memcpy(beacon + 18, sig, total - 18);

    lv_c2_send(beacon, total);

    g_state.last_beacon  = now;
    g_state.beacon_count++;
}
