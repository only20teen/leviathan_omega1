/*
 * LEVIATHAN — THINKER (Tier 1, Command)
 * Peacetime cognitive work. When threat is low, thinker drafts an RL
 * policy action, simulates its reward by perturbing a feature vector
 * through the anomaly detector, and feeds the result back to the RL
 * agent. It is the only role allowed to *learn* outside of combat.
 *
 * If threat rises above 0.5, thinker goes dormant so the live combat
 * roles (minuteman, goliath) get all the cycles.
 */

#include "../include/roles.h"

void lv_role_thinker(void) {
    if (g_state.threat_level > 0.5f) return;

    int action = lv_ai_rl_choose_action();

    float features[4] = {
        (float)g_state.is_debugged,
        (float)g_state.is_vm,
        (float)g_state.is_sandbox,
        (float)g_state.is_hypervisor
    };
    if (action >= 0 && action < 4) features[action] += 0.1f;

    float reward = 1.0f - lv_ai_anomaly_check(features);
    int next_state = (int)(g_state.threat_level * 100.0f);

    lv_ai_rl_learn(action, reward, next_state);
    lv_ai_anomaly_update(features);

    if (g_state.threat_level < 0.05f) {
        lv_ai_self_heal_check();
    }
}
