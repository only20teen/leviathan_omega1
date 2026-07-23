/*
 * LEVIATHAN — SWARM GOSSIP (Tier 5, Swarm)
 * Encodes a GossipMessage and broadcasts it to peers + C2 fallback.
 * Carries our node identity, peer topology digest, signed state
 * snapshot so peers can update their view of us without waiting for a
 * beacon round.
 *
 * Layout:
 *   [u32 node_id][u32 mod_count][u32 peers][u32 infections]
 *   [u8 mode][u8 threat*255][u64 now][SHA3-512(msg[..40])]
 */

#include "../include/roles.h"

void lv_role_swarm_gossip(void) {
    u8 msg[64 + SHA3_512_BYTES];
    u32 p = 0;
    *(u32 *)(msg + p) = g_state.node_id;          p += 4;
    *(u32 *)(msg + p) = g_state.mod_count;        p += 4;
    *(u32 *)(msg + p) = g_state.peer_count;       p += 4;
    *(u32 *)(msg + p) = g_state.infection_count;  p += 4;
    msg[p++] = (u8)g_state.mode;
    float t = g_state.threat_level;
    if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
    msg[p++] = (u8)(t * 255.0f);
    *(u64 *)(msg + p) = GetTickCount64();          p += 8;

    sha3_512(msg, p, msg + p);
    p += SHA3_512_BYTES;

    lv_swarm_gossip(msg, p);
    lv_c2_send(msg, p);
}
