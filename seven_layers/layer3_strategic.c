/*
 * LAYER 3: STRATEGIC — Game theory, minimax, Nash equilibrium
 *
 * Long-term planning. Multi-step reasoning.
 * Math:
 *   Payoff matrix M[i][j] = our action i vs adversary action j
 *   Minimax: max_i min_j M[i][j]  (maximize worst case)
 *   Nash: find p* where neither side benefits from deviating
 *   Mixed strategy: p* via support enumeration / fictitious play
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer3_strategic_init(void) {
    Layer3State *s = &g_cog.strategic;
    memset(s, 0, sizeof(*s));

    /* Initialize payoff matrix with domain knowledge */
    /* Rows = our actions, Cols = adversary actions (monitor, analyze, respond, ignore) */
    /* Default: modest positive for stealth, negative for aggression under monitoring */

    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        for (u32 j = 0; j < LAYER_ACTIONS; j++) {
            /* Base payoff: slight preference for low-key actions */
            s->payoff_matrix[i][j] = 0.0f;
        }
    }

    /* Our action 0 (beacon): good when adversary ignores, bad when monitoring */
    s->payoff_matrix[0][3] = 0.5f;   /* beacon vs ignore = good */
    s->payoff_matrix[0][0] = -0.3f;  /* beacon vs monitor = risky */
    s->payoff_matrix[0][1] = -0.5f;  /* beacon vs analyze = bad */
    s->payoff_matrix[0][2] = -0.8f;  /* beacon vs respond = very bad */

    /* Action 1 (scan): moderate risk/reward */
    s->payoff_matrix[1][3] = 0.6f;
    s->payoff_matrix[1][0] = -0.4f;
    s->payoff_matrix[1][1] = -0.2f;
    s->payoff_matrix[1][2] = -0.6f;

    /* Action 4 (evade): great under threat, neutral otherwise */
    s->payoff_matrix[4][0] = 0.7f;
    s->payoff_matrix[4][1] = 0.5f;
    s->payoff_matrix[4][2] = 0.3f;
    s->payoff_matrix[4][3] = -0.1f;

    /* Action 5 (exfil): high reward but high risk */
    s->payoff_matrix[5][3] = 0.9f;
    s->payoff_matrix[5][0] = -0.7f;
    s->payoff_matrix[5][1] = -0.5f;
    s->payoff_matrix[5][2] = -0.9f;

    /* Action 7 (heal): always positive under threat */
    s->payoff_matrix[7][0] = 0.4f;
    s->payoff_matrix[7][1] = 0.3f;
    s->payoff_matrix[7][2] = 0.2f;
    s->payoff_matrix[7][3] = 0.1f;

    /* Uniform initial mixed strategy */
    float uniform = 1.0f / (float)LAYER_ACTIONS;
    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        s->mixed_strategy[i] = uniform;
        s->adversary_model[i] = uniform;
    }

    s->planning_horizon = 64;
    s->risk_tolerance = 0.5f;
    s->minimax_value = 0.0f;
}

/* Compute minimax value: max_i min_j M[i][j] */
static float compute_minimax(const float M[LAYER_ACTIONS][LAYER_ACTIONS]) {
    float best_worst = -1e30f;
    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        float worst = 1e30f;
        for (u32 j = 0; j < LAYER_ACTIONS; j++) {
            if (M[i][j] < worst) worst = M[i][j];
        }
        if (worst > best_worst) best_worst = worst;
    }
    return best_worst;
}

/* Fictitious play: iterate to approximate Nash equilibrium */
static void fictitious_play(Layer3State *s, u32 iterations) {
    float our_counts[LAYER_ACTIONS];
    float adv_counts[LAYER_ACTIONS];
    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        our_counts[i] = s->mixed_strategy[i];
        adv_counts[i] = s->adversary_model[i];
    }

    for (u32 iter = 0; iter < iterations; iter++) {
        /* Our best response to adversary's current mixed strategy */
        float our_best_val = -1e30f;
        u8 our_best = 0;
        for (u32 i = 0; i < LAYER_ACTIONS; i++) {
            float val = 0.0f;
            for (u32 j = 0; j < LAYER_ACTIONS; j++) {
                val += s->payoff_matrix[i][j] * (adv_counts[j] / (iter + 1.0f));
            }
            if (val > our_best_val) { our_best_val = val; our_best = i; }
        }

        /* Adversary best response (minimizing our payoff) */
        float adv_best_val = 1e30f;
        u8 adv_best = 0;
        for (u32 j = 0; j < LAYER_ACTIONS; j++) {
            float val = 0.0f;
            for (u32 i = 0; i < LAYER_ACTIONS; i++) {
                val += s->payoff_matrix[i][j] * (our_counts[i] / (iter + 1.0f));
            }
            if (val < adv_best_val) { adv_best_val = val; adv_best = j; }
        }

        /* Update counts */
        our_counts[our_best] += 1.0f;
        adv_counts[adv_best] += 1.0f;
    }

    /* Normalize to mixed strategies */
    float our_sum = 0.0f, adv_sum = 0.0f;
    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        our_sum += our_counts[i];
        adv_sum += adv_counts[i];
    }
    if (our_sum > 0) for (u32 i = 0; i < LAYER_ACTIONS; i++)
        s->mixed_strategy[i] = our_counts[i] / our_sum;
    if (adv_sum > 0) for (u32 i = 0; i < LAYER_ACTIONS; i++)
        s->adversary_model[i] = adv_counts[i] / adv_sum;
}

void layer3_strategic_process(void) {
    Layer3State *s = &g_cog.strategic;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_STRATEGIC + 1)], &msg)) {
        switch (msg.type) {
            case MSG_ACTION_SELECTED: {
                /* Layer 2 reports what action was taken — update adversary model */
                if (msg.length >= 2) {
                    u8 action = msg.payload[0];
                    float reward = (float)msg.payload[1] / 255.0f;

                    /* Adjust payoff matrix based on observed reward */
                    if (action < LAYER_ACTIONS) {
                        /* Bayesian update: if reward was good, increase payoff */
                        float learn = 0.05f;
                        for (u32 j = 0; j < LAYER_ACTIONS; j++) {
                            s->payoff_matrix[action][j] += learn * (reward - s->payoff_matrix[action][j]);
                        }
                    }
                }
                break;
            }

            case MSG_THREAT_DETECTED: {
                /* Under threat: shift strategy toward evasion */
                if (msg.length >= 1) {
                    float threat = (float)msg.payload[0] / 255.0f;
                    /* Increase weight on evasion actions */
                    s->payoff_matrix[4][2] += threat * 0.1f;  /* evade vs respond */
                    s->payoff_matrix[7][2] += threat * 0.1f;  /* heal vs respond */
                    /* Decrease aggressive payoffs */
                    s->payoff_matrix[5][0] -= threat * 0.1f;  /* exfil vs monitor */
                }
                break;
            }

            default: break;
        }
    }

    /* Run fictitious play to converge toward Nash equilibrium */
    fictitious_play(s, 32);

    /* Compute minimax value */
    s->minimax_value = compute_minimax(s->payoff_matrix);

    /* Sample action from mixed strategy */
    u32 seed = (u32)(GetTickCount64() ^ (g_cog.global_tick << 13));
    seed = seed * 1103515245u + 12345u;
    float rand_val = (float)(seed >> 16) / (float)0xFFFF;

    float cumprob = 0.0f;
    u8 selected_action = 0;
    for (u32 i = 0; i < LAYER_ACTIONS; i++) {
        cumprob += s->mixed_strategy[i];
        if (rand_val < cumprob) {
            selected_action = (u8)i;
            break;
        }
    }

    /* Adjust risk tolerance based on minimax */
    if (s->minimax_value < 0.0f) {
        s->risk_tolerance = fmaxf(0.1f, s->risk_tolerance - 0.01f);
    } else {
        s->risk_tolerance = fminf(0.9f, s->risk_tolerance + 0.01f);
    }

    /* Report strategy upward */
    u8 strategy_report[3];
    strategy_report[0] = selected_action;
    strategy_report[1] = (u8)(s->minimax_value * 127.0f + 128.0f);  /* signed → unsigned */
    strategy_report[2] = (u8)(s->risk_tolerance * 255.0f);
    layer_send_up(LAYER_STRATEGIC, MSG_STRATEGY_UPDATE,
                  strategy_report, sizeof(strategy_report), PRIO_NORMAL);
}
