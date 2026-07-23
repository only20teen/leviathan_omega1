/*
 * LEVIATHAN — ANT COLONY OPTIMIZATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static float s_pheromone[SW_MAX_PEERS];
static const float s_evap = 0.5f;
static const float s_deposit = 0.3f;

void sw_ant_colony_optimize(void) {
    u32 i, j;
    float best = 0.0f;
    u32 best_peer = 0;

    for (i = 0; i < g_state.peer_count; i++) {
        s_pheromone[i] = (1.0f - s_evap) * s_pheromone[i];
        if (g_state.peers[i].reliability > best) {
            best = g_state.peers[i].reliability;
            best_peer = i;
        }
    }
    s_pheromone[best_peer] += s_deposit;
    /* Steer task assignment to high-pheromone peers */
    for (j = 0; j < g_state.peer_count; j++) {
        if (s_pheromone[j] > 0.5f)
            sw_weighted_dispatch();
    }
}
