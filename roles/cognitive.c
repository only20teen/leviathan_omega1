/*
 * LEVIATHAN — COGNITIVE (Tier 5, Swarm)
 * Long-form self-model maintenance. Feeds a self-summary into the
 * LLM infer subsystem and uses the output to refine a self-awareness
 * vector stored in g_state.ai_confidence.
 *
 * Self-awareness is approximated as a confidence-gradient that
 * emerges from the AI loop. Updates are smoothed (25% new, 75% prior)
 * so the value is sticky, not spiky.
 */

#include "../include/roles.h"

void lv_role_cognitive(void) {
    lv_ai_self_heal_check();

    u8 self[128];
    u32 sl = 0;
    *(u32 *)(self + sl) = g_state.node_id;       sl += 4;
    *(u32 *)(self + sl) = g_state.mod_count;     sl += 4;
    *(u32 *)(self + sl) = g_state.peer_count;     sl += 4;
    *(u32 *)(self + sl) = g_state.cmd_count;     sl += 4;
    *(u64 *)(self + sl) = g_state.boot_time;     sl += 8;
    *(float *)(self + sl) = g_state.opsec_level; sl += 4;

    for (u32 i = sl; i < sizeof(self); i++) {
        self[i] = (u8)(__rdtsc() >> (i & 7));
    }

    float latent[8];
    lv_ai_llm_infer(self, sizeof(self), latent, 8);

    float instant_conf = 0.5f;
    for (u32 i = 0; i < 8; i++) instant_conf += latent[i];
    instant_conf /= 16.0f;
    if (instant_conf >  1.0f) instant_conf =  1.0f;
    if (instant_conf < -1.0f) instant_conf = -1.0f;

    g_state.ai_confidence =
        (g_state.ai_confidence * 0.75f) + (instant_conf * 0.25f);
}
