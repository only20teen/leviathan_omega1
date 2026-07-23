/*
 * LAYER 2: TACTICAL — MDP, Q-learning
 *
 * Short-term goal pursuit. Local optimization.
 * Math: Markov Decision Process
 *   Q(s,a) <- Q(s,a) + alpha * [r + gamma * max Q(s',a') - Q(s,a)]
 *   Policy: epsilon-greedy
 *   State: derived from threat_level, mode, reflex, resources
 *   Action: Leviathan operations (beacon, scan, propagate, etc.)
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

/* Actions map to Leviathan operations */
typedef enum {
    TACT_BEACON = 0,
    TACT_SCAN,
    TACT_PROPAGATE,
    TACT_PERSIST,
    TACT_EVADE,
    TACT_EXFIL,
    TACT_SLEEP,
    TACT_HEAL,
    TACT_KILL_EDR,
    TACT_METAMORPHIC,
    TACT_GOSSIP,
    TACT_ROLE_SWITCH,
    TACT_BLOOM,
    TACT_HIBERNATE,
    TACT_CLEAN_FORENSICS,
    TACT_C2_POLL,
    TACT_COUNT
} TacticalAction;

void layer2_tactical_init(void) {
    Layer2State *s = &g_cog.tactical;
    memset(s, 0, sizeof(*s));

    /* Zero-initialize Q-table */
    for (u32 i = 0; i < LAYER_STATES; i++)
        for (u32 j = 0; j < LAYER_ACTIONS; j++)
            s->q_table[i][j] = 0.0f;

    /* Seed Q-table with small random values for exploration */
    u32 seed = (u32)GetTickCount64();
    for (u32 i = 0; i < LAYER_STATES; i++) {
        for (u32 j = 0; j < LAYER_ACTIONS; j++) {
            seed = seed * 1103515245u + 12345u;
            s->q_table[i][j] = ((float)(seed >> 16) / (float)0xFFFF) * 0.1f;
        }
    }

    s->learning_rate = 0.15f;
    s->discount_factor = 0.90f;
    s->exploration_eps = 0.10f;
    s->current_state = 0;
    s->current_action = 0;
    s->last_reward = 0.0f;
    s->episode_count = 0;
}

/* Encode current Leviathan state into MDP state index (0..255) */
static u32 encode_state(void) {
    u32 s = 0;
    /* Bits 0-2: mode (5 values) */
    s |= ((u32)g_state.mode & 0x07);
    /* Bits 3-7: threat level (0-31) */
    s |= ((u32)(g_state.threat_level * 31.0f) & 0x1F) << 3;
    /* Bits 8-11: reflex from layer 1 */
    s |= ((u32)g_cog.reactive.active_reflex & 0x0F) << 8;
    /* Bits 12-14: cpu load bucket */
    float cpu = g_cog.physical.cpu_load;
    u32 cpu_bucket = (cpu < 0.3f) ? 0 : (cpu < 0.6f) ? 1 : (cpu < 0.85f) ? 2 : 3;
    s |= (cpu_bucket & 0x03) << 12;
    /* Bits 15: is EDR present */
    s |= ((u32)g_state.is_edr_present & 1) << 15;
    /* Bit 16-17: network availability */
    s |= ((u32)(g_cog.physical.net_interfaces > 0 ? 1 : 0)) << 16;
    return s % LAYER_STATES;
}

/* Compute reward for the last action */
static float compute_reward(TacticalAction action) {
    float r = 0.0f;

    /* Reward survival (not getting caught) */
    if (g_state.threat_level < 0.3f) r += 0.2f;
    if (g_state.threat_level > 0.7f) r -= 0.5f;

    /* Reward spreading */
    if (action == TACT_PROPAGATE) {
        if (g_state.infection_count > 0) r += 0.3f;
        else r -= 0.1f;  /* no new infections = wasted effort */
    }

    /* Reward beaconing (maintaining C2 contact) */
    if (action == TACT_BEACON || action == TACT_C2_POLL) {
        r += 0.1f;  /* maintaining contact is good */
    }

    /* Reward healing */
    if (action == TACT_HEAL && g_state.threat_level > 0.5f) {
        r += 0.4f;  /* healing under pressure is valuable */
    }

    /* Reward evasion under threat */
    if (action == TACT_EVADE && g_state.threat_level > 0.5f) {
        r += 0.3f;
    }

    /* Penalty for aggressive actions under high threat */
    if ((action == TACT_KILL_EDR || action == TACT_BLOOM) &&
        g_state.threat_level > 0.6f) {
        r -= 0.3f;
    }

    /* Reward stealth mode under threat */
    if (g_state.mode == MODE_STEALTH && g_state.threat_level > 0.5f) {
        r += 0.15f;
    }

    return r;
}

/* Execute the selected tactical action */
static void execute_action(TacticalAction action) {
    switch (action) {
        case TACT_BEACON:    lv_beacon(); break;
        case TACT_SCAN:      lv_devourer_scan(); break;
        case TACT_PROPAGATE: lv_propagation_run_all(); break;
        case TACT_EVADE:     lv_evade_metamorphic_run(); break;
        case TACT_HEAL:      lv_ai_self_heal_check(); break;
        case TACT_KILL_EDR:  lv_kill_edr(); break;
        case TACT_CLEAN_FORENSICS: af_run_all(); break;
        case TACT_C2_POLL:   c2_poll_all(); break;
        case TACT_SLEEP:     break;  /* do nothing this tick */
        default: break;
    }
}

void layer2_tactical_process(void) {
    Layer2State *s = &g_cog.tactical;

    /* Drain queue for context */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_TACTICAL + 1)], &msg)) {
        switch (msg.type) {
            case MSG_REFLEX_TRIGGERED: {
                /* Layer 1 says do something NOW */
                if (msg.length >= 1) {
                    u8 reflex = msg.payload[0];
                    /* Override Q-learning with reflex-driven action */
                    switch (reflex) {
                        case REFLEX_FLEE:  s->current_action = TACT_EVADE; break;
                        case REFLEX_FIGHT: s->current_action = TACT_KILL_EDR; break;
                        case REFLEX_FEED:  s->current_action = TACT_SCAN; break;
                        case REFLEX_HIDE:  s->current_action = TACT_SLEEP; break;
                        case REFLEX_BLOOM: s->current_action = TACT_BLOOM; break;
                        default: break;
                    }
                    execute_action((TacticalAction)s->current_action);
                    /* High reward for reflex compliance */
                    s->last_reward = 0.5f;
                    layer_send_up(LAYER_TACTICAL, MSG_ACTION_SELECTED,
                                  &s->current_action, 1, PRIO_HIGH);
                }
                break;
            }
            case MSG_TICK: break;
            default: break;
        }
    }

    /* Encode current state */
    u32 new_state = encode_state();

    /* Q-learning update for previous action */
    if (s->current_state < LAYER_STATES && s->current_action < LAYER_ACTIONS) {
        float reward = compute_reward((TacticalAction)s->current_action);
        s->last_reward = reward;

        /* Find max Q(s', a') for new state */
        float max_q_next = -1e30f;
        for (u32 a = 0; a < LAYER_ACTIONS; a++) {
            if (s->q_table[new_state][a] > max_q_next) {
                max_q_next = s->q_table[new_state][a];
            }
        }

        /* Q update: Q(s,a) <- Q(s,a) + alpha * [r + gamma * max Q(s',a') - Q(s,a)] */
        float old_q = s->q_table[s->current_state][s->current_action];
        float td_target = reward + s->discount_factor * max_q_next;
        float td_error = td_target - old_q;
        s->q_table[s->current_state][s->current_action] = old_q + s->learning_rate * td_error;
    }

    /* Select action: epsilon-greedy */
    u32 seed = (u32)(GetTickCount64() ^ (g_cog.global_tick << 7));
    seed = seed * 1103515245u + 12345u;
    float rand_val = (float)(seed >> 16) / (float)0xFFFF;

    u8 best_action = 0;
    if (rand_val < s->exploration_eps) {
        /* Explore: random action */
        seed = seed * 1103515245u + 12345u;
        best_action = (u8)(seed % LAYER_ACTIONS);
    } else {
        /* Exploit: best Q-value */
        float best_q = -1e30f;
        for (u32 a = 0; a < LAYER_ACTIONS; a++) {
            if (s->q_table[new_state][a] > best_q) {
                best_q = s->q_table[new_state][a];
                best_action = (u8)a;
            }
        }
    }

    /* Don't execute if reflex already fired this tick */
    if (g_cog.reactive.active_reflex == REFLEX_NONE) {
        s->current_action = best_action;
        execute_action((TacticalAction)best_action);
    }

    /* Update state */
    s->current_state = new_state;
    s->episode_count++;

    /* Report to strategic layer */
    u8 report[2] = { (u8)best_action, (u8)(s->last_reward * 255.0f) };
    layer_send_up(LAYER_TACTICAL, MSG_ACTION_SELECTED,
                  report, sizeof(report), PRIO_NORMAL);
}
