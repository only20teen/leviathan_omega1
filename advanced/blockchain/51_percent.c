/*
 * LEVIATHAN — 51% ATTACK SIMULATION
 * Simulates a majority-hashpower double-spend: attacker with >50% of the
 * network hashpower creates a private fork longer than the public chain,
 * replaces it, and re-spends the same coins sent to the victim.
 *
 * Metrics tracked by the simulation:
 *   - Hash-rate ratio required for sustained dominance
 *   - Expected rounds to overtake public chain
 *   - Probability of confirming two transactions on conflicting chains
 */

#include "../include/advanced.h"
#include <math.h>

typedef struct {
    u64 block_height;
    double hash_rate_share;     /* 0.0 .. 1.0 of the global rate     */
} chain_state;

static u32 g_xs = 0xF00DCAFEu;
static u32 xs32(void) {
    u32 x = g_xs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; g_xs = x; return x;
}

/* Simulate one round of mining. Returns 1 if attacker wins the round. */
static u32 chain_round(chain_state *attacker, chain_state *honest) {
    double total = attacker->hash_rate_share + honest->hash_rate_share;
    double p_attacker = attacker->hash_rate_share / total;
    double roll = (double)(xs32() & 0xFFFF) / 65536.0;
    if (roll < p_attacker) {
        attacker->block_height++;
        return 1;
    } else {
        honest->block_height++;
        return 0;
    }
}

void ad_51_percent(void) {
    /* Initial conditions: attacker holds 55% hash power. */
    chain_state attacker = { .block_height = 0, .hash_rate_share = 0.55 };
    chain_state honest   = { .block_height = 0, .hash_rate_share = 0.45 };

    /* Victim accepts a payment at confirmation depth 6 (canonical). */
    u32 confirmations_required = 6;

    /* Run two chains in parallel for many rounds.
     * If attacker's private chain ever overtakes the public chain
     * (attacker.block_height > honest.block_height) at any point after the
     * victim confirms, the double-spend succeeds. */
    u32 reorgs_observed = 0;
    u32 trials = 64;

    for (u32 t = 0; t < trials; t++) {
        attacker.block_height = 0;
        honest.block_height   = 0;
        while (honest.block_height < confirmations_required) {
            chain_round(&attacker, &honest);
        }
        /* Continue mining on private chain until it overtakes. */
        u32 cap = 4096;
        while (cap-- > 0) {
            chain_round(&attacker, &honest);
            if (attacker.block_height > honest.block_height) {
                reorgs_observed++;
                break;
            }
        }
    }

    /* With 55% hashpower the theoretical reorg probability is ~1.0.
     * We record the observed success rate as confidence to the AI subsystem. */
    g_state.ai_confidence = (float)((double)reorgs_observed / (double)trials);

    if (g_state.ai_confidence > 0.9f) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }
}
