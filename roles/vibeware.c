/*
 * LEVIATHAN — VIBEWARE (Tier 4, Innovation)
 * Maps the live anomaly score to a position in a fixed tactic catalog
 * and emits a small 2-byte index + score digest so the operator can
 * name the attack archetype currently active in the swarm.
 */

#include "../include/roles.h"

static const char *g_tactic_names[] = {
    "amplification", "sublimation", "obfuscation",
    "singularity",   "resonance",     "transmigration",
    "ascension",     "syzygy",        "autoimmune",
    "phenomenon",    "epiphany",       "vibe alignment"
};
#define N_TACTICS (sizeof(g_tactic_names)/sizeof(g_tactic_names[0]))

void lv_role_vibeware(void) {
    float features[4] = {
        (float)g_state.is_debugged,
        (float)g_state.is_vm,
        (float)g_state.is_sandbox,
        g_state.threat_level
    };
    float score = lv_ai_anomaly_check(features);
    if (score < 0.0f) score = 0.0f;
    if (score > 1.0f) score = 1.0f;

    u32 idx = (u32)(score * (N_TACTICS - 1));

    u8 report[32];
    u32 p = 0;
    *(u32 *)(report + p) = 0x56494245;       /* "VIBE" */
    p += 4;
    report[p++] = (u8)idx;
    report[p++] = (u8)(score * 255.0f);
    *(u32 *)(report + p) = g_state.mod_count;
    p += 4;
    lv_c2_send(report, p);
}
