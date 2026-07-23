/*
 * LEVIATHAN — OVERMIND (Tier 1, Command)
 * Highest strategic authority below the operator. Anneals threat
 * assessment from raw boolean signals + the AI anomaly subsystem and
 * selects the global OpMode. Mode transitions are smoothed so the
 * swarm never slams from ACTIVE to DESTRUCTION in one tick.
 *
 * Transitions:
 *   threat > 0.85 → MODE_DESTRUCTION (broadcast 0xFF alert)
 *   threat > 0.55 → MODE_STEALTH
 *   threat > 0.25 → MODE_AGGRESSIVE
 *   otherwise     → MODE_ACTIVE
 */

#include "../include/roles.h"

void lv_role_overmind(void) {
    float fb[4] = {
        (float)g_state.is_debugged,
        (float)g_state.is_vm,
        (float)g_state.is_sandbox,
        (float)g_state.is_hypervisor
    };
    float ai_threat = lv_ai_anomaly_check(fb);

    float raw = 0.30f * (float)g_state.is_debugged +
                0.20f * (float)g_state.is_vm +
                0.20f * (float)g_state.is_sandbox +
                0.10f * (float)g_state.is_hypervisor;
    float net = (0.70f * ai_threat) + (0.30f * raw);

    g_state.threat_level = (g_state.threat_level * 0.7f) + (net * 0.3f);
    g_state.opsec_level  = 1.0f - g_state.threat_level;

    if (g_state.threat_level > 0.85f)      g_state.mode = MODE_DESTRUCTION;
    else if (g_state.threat_level > 0.55f) g_state.mode = MODE_STEALTH;
    else if (g_state.threat_level > 0.25f) g_state.mode = MODE_AGGRESSIVE;
    else                                   g_state.mode = MODE_ACTIVE;

    lv_ai_anomaly_update(fb);

    if (g_state.mode == MODE_DESTRUCTION) {
        u8 alert = 0xFF;
        lv_c2_send(&alert, 1);
    }
}
