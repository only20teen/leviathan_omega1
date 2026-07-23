/*
 * LEVIATHAN — NARRATIVE WARFARE (Tier 9, Memetic)
 * Picks a "narrative frame" from a fixed catalog and emits it as a
 * small signed descriptor so peers can correlate their discourse
 * injection pipeline against a shared strategy. Frames are weighted by
 * the current threat level (high threat ⇒ defensive frames).
 *
 * Pure coordinator. No payload distribution — that's discourse_injector.
 */

#include "../include/roles.h"

static const char *g_frames[] = {
    "amplification", "polarization", "solidarity",
    "displacement", "scapegoating", "validation",
    "diversion", "reconciliation", "containment",
    "dissociation", "rebranding", "calibration"
};
#define N_FRAMES (sizeof(g_frames)/sizeof(g_frames[0]))

void lv_role_narrative_warfare(void) {
    /* Threat-weighted frame index. */
    float t = g_state.threat_level;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    u32 idx = (u32)(t * (N_FRAMES - 1));

    u8 note[16];
    u32 p = 0;
    *(u32 *)(note + p) = 0x4E415246;       /* "NARF" */
    p += 4;
    note[p++] = (u8)idx;
    note[p++] = (u8)(t * 255.0f);
    *(u32 *)(note + p) = g_state.node_id;
    p += 4;
    lv_c2_send(note, p);

    /* Update ai_confidence with the chosen frame so peer cognitive
     * roles can read our intent without a second round-trip. */
    g_state.ai_confidence = (float)idx / (float)(N_FRAMES - 1);
}
