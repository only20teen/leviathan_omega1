/*
 * LEVIATHAN — WHALE OPTIMIZATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_whale_optimize(void) {
    u32 i;
    u32 best = 0;
    float best_fit = -1.0f;
    for (i = 0; i < g_state.peer_count; i++) {
        if (g_state.peers[i].reliability > best_fit) {
            best_fit = g_state.peers[i].reliability;
            best = i;
        }
    }
    /* encircling: move others toward best with shrinking spiral */
    for (i = 0; i < g_state.peer_count; i++) {
        if (i == best) continue;
        g_state.peers[i].reliability = 0.7f * g_state.peers[i].reliability +
            0.3f * g_state.peers[best].reliability;
    }
}
