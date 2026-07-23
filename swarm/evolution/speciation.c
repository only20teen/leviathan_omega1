/*
 * LEVIATHAN — SPECIATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_speciation(void) {
    u32 species[64] = {0};
    u32 num_species = 0;
    u32 i, j, k;
    for (i = 0; i < g_swarm_pop.pop_size; i++) {
        if (species[i] != 0) continue;
        num_species++;
        species[i] = num_species;
        for (j = i + 1; j < g_swarm_pop.pop_size; j++) {
            if (species[j] != 0) continue;
            u32 diff = 0;
            for (k = 0; k < SW_MAX_CHROMOSOME; k++)
                diff += __popcnt(g_swarm_pop.pop[i].chromosome[k] ^
                                 g_swarm_pop.pop[j].chromosome[k]);
            if (diff < SW_MAX_CHROMOSOME * 2) species[j] = num_species;
        }
    }
}
