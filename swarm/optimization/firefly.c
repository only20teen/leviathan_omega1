/*
 * LEVIATHAN — FIREFLY ALGORITHM
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_firefly_optimize(void) {
    u32 i, j;
    for (i = 0; i < g_state.peer_count; i++) {
        for (j = i + 1; j < g_state.peer_count; j++) {
            float bi = g_state.peers[i].reliability;
            float bj = g_state.peers[j].reliability;
            if (bi < bj) {
                /* Move toward brighter peer */
                g_state.peers[i].reliability =
                    0.5f * bi + 0.5f * bj;
                g_state.peers[i].latency_ms =
                    (g_state.peers[i].latency_ms + g_state.peers[j].latency_ms) / 2;
            }
        }
    }
}
