/*
 * LEVIATHAN — MUTATION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static float sw_fitness_eval(const SwIndividual *ind) {
    if (!ind) return 0.0f;
    float sum = 0.0f;
    u32 i;
    for (i = 0; i < ind->length; i++)
        sum += (float)((ind->chromosome[i] & 0x0F) ^ 0x05) / 255.0f;
    return sum / ind->length;
}

void sw_mutate(SwIndividual *ind) {
    u32 i, n_bits;
    u8 r;
    if (!ind) return;
    lv_crypto_random(&r, 1);
    if ((r / 255.0f) < g_swarm_pop.mutation_rate) {
        lv_crypto_random(&r, 1);
        n_bits = r % 4 + 1;
        for (i = 0; i < n_bits; i++) {
            lv_crypto_random(&r, 1);
            u32 byte = r % ind->length;
            lv_crypto_random(&r, 1);
            u32 bit = r & 7;
            ind->chromosome[byte] ^= (1 << bit);
        }
        ind->fitness = sw_fitness_eval(ind);
    }
}
