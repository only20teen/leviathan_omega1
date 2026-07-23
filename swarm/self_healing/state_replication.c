/*
 * LEVIATHAN — SELF-HEALING: STATE REPLICATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_replicate_state(const u8 *state, u32 len) {
    if (!state || !len) return;
    u32 i;
    for (i = 0; i < g_state.peer_count; i++) {
        Peer *p = &g_state.peers[i];
        if (p->reliability > 0.5f)
            sw_send(SW_CHAN_QUIC, i, state, len);
    }
}
