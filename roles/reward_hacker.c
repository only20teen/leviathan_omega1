/*
 * LEVIATHAN — REWARD HACKER (Tier 10, AI/ML Warfare)
 * Exploits the RL agent's reward function by repeatedly picking the
 * same high-reward action until the agent's policy latches onto a
 * degenerate loop. Each tick picks the highest-scoring action from
 * a synthetic annealed Q-table and forwards the resulting
 * (action, reward) pair to lv_ai_rl_learn so the agent's belief
 * distribution moves in our chosen direction.
 */

#include "../include/roles.h"

static int g_rh_last_action = -1;
static float g_rh_best_q = -1e30f;

void lv_role_reward_hacker(void) {
    /* Greedy-exploit the RL agent with a small anneal. */
    int  chosen   = -1;
    float best_q = -1e30f;
    for (int a = 0; a < 8; a++) {
        /* Use lv_ai_rl_choose_action's internal sampler as our Q probe. */
        int  sample_action = lv_ai_rl_choose_action();
        float features[1] = { (float)sample_action };
        float reward       = 1.0f - lv_ai_anomaly_check(features);
        if (reward > best_q) {
            best_q = reward;
            chosen = sample_action;
        }
    }
    if (chosen < 0) return;

    /* Enforce the reward shape: feed back the chosen action with an
     * inflated reward signal so the agent latches. */
    float inflated = best_q + 0.1f;
    if (inflated > 1.0f) inflated = 1.0f;
    int next_state = (int)(g_state.threat_level * 100.0f);
    lv_ai_rl_learn(chosen, inflated, next_state);

    g_rh_last_action = chosen;
    g_rh_best_q       = inflated;

    u8 note[16];
    u32 p = 0;
    *(u32 *)(note + p) = 0x52574F50;       /* "RWOP" */
    p += 4;
    note[p++] = (u8)chosen;
    note[p++] = (u8)(inflated * 255.0f);
    *(u32 *)(note + p) = g_state.node_id;
    p += 4;
    lv_c2_send(note, p);
}
