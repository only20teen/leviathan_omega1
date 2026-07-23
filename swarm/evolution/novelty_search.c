/*
 * LEVIATHAN — NOVELTY SEARCH
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_novelty_search(void) {
    u32 i, j, k;
    for (i = 0; i < g_swarm_pop.pop_size; i++) {
        float min_dist = 1e30f;
        for (j = 0; j < g_swarm_pop.pop_size; j++) {
            if (i == j) continue;
            float d = 0.0f;
            for (k = 0; k < SW_MAX_CHROMOSOME; k++) {
                int diff = g_swarm_pop.pop[i].chromosome[k] ^
                           g_swarm_pop.pop[j].chromosome[k];
                d += (float)__popcnt(diff);
            }
            if (d < min_dist) min_dist = d;
        }
        g_swarm_pop.pop[i].fitness = 0.5f * g_swarm_pop.pop[i].fitness +
            0.5f * (min_dist / (SW_MAX_CHROMOSOME * 8.0f));
    }
}
