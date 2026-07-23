/*
 * LEVIATHAN — FITNESS EVALUATION + EVOLUTION INIT
 * This file holds the population init and shared fitness helper.
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static float sw_fitness_eval(const SwIndividual *ind) {
    if (!ind) return 0.0f;
    float sum = 0.0f;
    u32 i;
    for (i = 0; i < ind->length; i++) {
        float bit_count = (float)((ind->chromosome[i] & 0x0F) ^ 0x05);
        sum += bit_count / 255.0f;
    }
    return sum / ind->length;
}

void sw_evolution_init(void) {
    u32 i;
    memset(&g_swarm_pop, 0, sizeof(g_swarm_pop));
    g_swarm_pop.pop_size = (g_state.peer_count < 64) ? g_state.peer_count : 64;
    if (g_swarm_pop.pop_size == 0) g_swarm_pop.pop_size = 8;
    g_swarm_pop.mutation_rate = 0.05f;
    g_swarm_pop.crossover_rate = 0.7f;
    g_swarm_pop.best_idx = 0;
    for (i = 0; i < g_swarm_pop.pop_size; i++) {
        lv_crypto_random(g_swarm_pop.pop[i].chromosome, SW_MAX_CHROMOSOME);
        g_swarm_pop.pop[i].length = SW_MAX_CHROMOSOME;
        g_swarm_pop.pop[i].fitness = 0.0f;
        g_swarm_pop.pop[i].generation = 0;
        g_swarm_pop.pop[i].origin_id = g_state.node_id;
    }
}

void sw_fitness_all(void) {
    u32 i;
    for (i = 0; i < g_swarm_pop.pop_size; i++) {
        g_swarm_pop.pop[i].fitness = sw_fitness_eval(&g_swarm_pop.pop[i]);
        if (g_swarm_pop.pop[i].fitness > g_swarm_pop.best_fitness) {
            g_swarm_pop.best_fitness = g_swarm_pop.pop[i].fitness;
            g_swarm_pop.best_idx = i;
            g_swarm_pop.stagnant = 0;
        }
    }
}

void sw_select_elite(void) {
    u32 i, j;
    SwIndividual tmp;
    for (i = 0; i < g_swarm_pop.pop_size; i++) {
        for (j = i + 1; j < g_swarm_pop.pop_size; j++) {
            if (g_swarm_pop.pop[j].fitness > g_swarm_pop.pop[i].fitness) {
                tmp = g_swarm_pop.pop[i];
                g_swarm_pop.pop[i] = g_swarm_pop.pop[j];
                g_swarm_pop.pop[j] = tmp;
            }
        }
    }
    g_swarm_pop.best_idx = 0;
    g_swarm_pop.best_fitness = g_swarm_pop.pop[0].fitness;
}
