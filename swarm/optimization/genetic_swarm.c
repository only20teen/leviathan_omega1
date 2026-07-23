/*
 * LEVIATHAN — GENETIC SWARM OPTIMIZATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_genetic_swarm_optimize(void) {
    sw_fitness_all();
    sw_select_elite();
    sw_crossover();
    {
        u32 i;
        for (i = 0; i < g_swarm_pop.pop_size; i++)
            sw_mutate(&g_swarm_pop.pop[i]);
    }
    sw_fitness_all();
    g_swarm_pop.generation++;
}
