/*
 * LEVIATHAN — BAT ALGORITHM
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_bat_optimize(void) {
    u32 i;
    float pulse = 0.5f;
    u8 r;
    for (i = 0; i < g_state.peer_count; i++) {
        lv_crypto_random(&r, 1);
        if ((r / 255.0f) < pulse) {
            /* Local search near best peer */
            g_state.peers[i].reliability =
                (g_state.peers[i].reliability + g_swarm_pso.gbest_score) / 2.0f;
        }
    }
}
