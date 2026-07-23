/*
 * LEVIATHAN — OPEN-ENDED EVOLUTION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_open_ended_evolve(void) {
    if (g_swarm_pop.stagnant > 20) {
        u32 i;
        for (i = g_swarm_pop.pop_size / 2; i < g_swarm_pop.pop_size; i++) {
            lv_crypto_random(g_swarm_pop.pop[i].chromosome, SW_MAX_CHROMOSOME);
        }
        g_swarm_pop.stagnant = 0;
    } else {
        g_swarm_pop.stagnant++;
    }
    sw_crossover();
    {
        u32 i;
        for (i = 0; i < g_swarm_pop.pop_size; i++)
            sw_mutate(&g_swarm_pop.pop[i]);
    }
    sw_fitness_all();
    sw_select_elite();
    g_swarm_pop.generation++;
}
