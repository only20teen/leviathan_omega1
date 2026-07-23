/*
 * LEVIATHAN — GREY WOLF OPTIMIZER
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_grey_wolf_optimize(void) {
    u32 i;
    u32 alpha = 0, beta = 1, delta = 2;
    float alpha_fit = -1.0f, beta_fit = -1.0f, delta_fit = -1.0f;
    for (i = 0; i < g_state.peer_count; i++) {
        float f = g_state.peers[i].reliability;
        if (f > alpha_fit) { delta_fit = beta_fit; beta_fit = alpha_fit; alpha_fit = f; delta = beta; beta = alpha; alpha = i; }
        else if (f > beta_fit) { delta_fit = beta_fit; beta_fit = f; delta = beta; beta = i; }
        else if (f > delta_fit) { delta_fit = f; delta = i; }
    }
    /* pack members drift toward alpha/beta/delta */
    for (i = 0; i < g_state.peer_count; i++) {
        if (i == alpha || i == beta || i == delta) continue;
        g_state.peers[i].reliability =
            (g_state.peers[alpha].reliability +
             g_state.peers[beta].reliability +
             g_state.peers[delta].reliability) / 3.0f;
    }
}
