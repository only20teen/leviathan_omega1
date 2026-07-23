/*
 * LEVIATHAN — CROSSOVER
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_crossover(void) {
    u32 i, a, b, point;
    SwIndividual child;
    u8 r;

    for (i = 0; i < g_swarm_pop.pop_size; i += 2) {
        lv_crypto_random(&r, 1);
        if ((r / 255.0f) > g_swarm_pop.crossover_rate) continue;

        lv_crypto_random(&r, 1);
        a = r % g_swarm_pop.pop_size;
        lv_crypto_random(&r, 1);
        b = r % g_swarm_pop.pop_size;
        if (a == b) continue;

        point = (a + b) % SW_MAX_CHROMOSOME;
        memcpy(child.chromosome, g_swarm_pop.pop[a].chromosome, point);
        memcpy(child.chromosome + point,
               g_swarm_pop.pop[b].chromosome + point,
               SW_MAX_CHROMOSOME - point);
        child.length = SW_MAX_CHROMOSOME;
        child.generation = g_swarm_pop.generation + 1;
        child.origin_id = g_state.node_id;

        if (g_swarm_pop.pop[a].fitness < g_swarm_pop.pop[b].fitness)
            g_swarm_pop.pop[a] = child;
        else
            g_swarm_pop.pop[b] = child;
    }
}
