/*
 * LAYER 9: MULTIVERSAL — Counterfactual possible worlds
 *
 * Evaluates parallel scenarios: "What if we had done X?"
 * Math: Possible worlds semantics
 *   Each world w has utility U(w)
 *   Branching: each decision creates b new worlds
 *   Pruning: keep top-k by utility
 *   Counterfactual: P(Y|do(X)) vs P(Y|X=x)
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer9_multiversal_init(void) {
    Layer9State *s = &g_cog.multiversal;
    memset(s, 0, sizeof(*s));

    s->active_worlds = 1;       /* start with the actual world */
    s->current_world = 0;
    s->branching_factor = 3.0f;  /* 3 children per decision */
    s->pruning_threshold = 0.0f;

    /* Initialize with the actual world */
    s->world_utilities[0] = g_state.opsec_level - g_state.threat_level;
    for (u32 i = 1; i < 64; i++) {
        s->world_utilities[i] = -1e30f;  /* nonexistent */
        s->counterfactual_probs[i] = 0.0f;
    }
}

void layer9_multiversal_process(void) {
    Layer9State *s = &g_cog.multiversal;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_MULTIVERSAL + 1)], &msg)) {
        switch (msg.type) {
            case MSG_ANALOGY: break;
            default: break;
        }
    }

    /* Update actual world utility */
    s->world_utilities[s->current_world] =
        g_state.opsec_level - g_state.threat_level +
        (g_state.infection_count > 0 ? 0.1f : 0.0f) -
        (g_state.is_edr_present ? 0.2f : 0.0f);

    /* Generate counterfactual worlds: what if we had taken different actions? */
    u32 new_worlds = 0;
    float actions_to_try[4] = {0, 1, 4, 7};  /* beacon, scan, evade, heal */

    for (u32 i = 0; i < 4 && s->active_worlds + new_worlds < 64; i++) {
        u32 widx = s->active_worlds + new_worlds;
        /* Counterfactual utility: simulate the alternative action */
        float alt_utility = s->world_utilities[s->current_world];

        /* Simulate action effect on utility */
        switch ((u32)actions_to_try[i]) {
            case 0: /* beacon */
                alt_utility += 0.1f;  /* C2 contact is good */
                if (g_state.threat_level > 0.5f) alt_utility -= 0.3f;  /* risky under threat */
                break;
            case 1: /* scan */
                alt_utility += 0.15f;  /* discovery */
                if (g_state.threat_level > 0.6f) alt_utility -= 0.4f;
                break;
            case 4: /* evade */
                alt_utility += (g_state.threat_level > 0.4f) ? 0.3f : -0.1f;
                break;
            case 7: /* heal */
                alt_utility += (g_state.threat_level > 0.3f) ? 0.2f : 0.05f;
                break;
        }

        s->world_utilities[widx] = alt_utility;
        /* Counterfactual probability: based on how different the outcome is */
        float diff = fabsf(alt_utility - s->world_utilities[s->current_world]);
        s->counterfactual_probs[widx] = expf(-diff * 2.0f);  /* softmax-like */
        new_worlds++;
    }

    s->active_worlds += new_worlds;

    /* Prune: remove worlds below threshold */
    if (s->active_worlds > 32) {
        /* Keep only top-32 worlds by utility */
        for (u32 i = 0; i < s->active_worlds; i++) {
            for (u32 j = i + 1; j < s->active_worlds; j++) {
                if (s->world_utilities[j] > s->world_utilities[i]) {
                    float tmp = s->world_utilities[i];
                    s->world_utilities[i] = s->world_utilities[j];
                    s->world_utilities[j] = tmp;

                    tmp = s->counterfactual_probs[i];
                    s->counterfactual_probs[i] = s->counterfactual_probs[j];
                    s->counterfactual_probs[j] = tmp;
                }
            }
        }
        s->active_worlds = 32;
    }

    /* Find the best counterfactual (world with highest utility different from actual) */
    float best_counterfactual_utility = -1e30f;
    u32 best_world = s->current_world;
    for (u32 i = 0; i < s->active_worlds; i++) {
        if (i == s->current_world) continue;
        if (s->world_utilities[i] > best_counterfactual_utility) {
            best_counterfactual_utility = s->world_utilities[i];
            best_world = i;
        }
    }

    /* If a counterfactual world is significantly better, recommend it */
    if (best_counterfactual_utility > s->world_utilities[s->current_world] + 0.15f) {
        u8 report[4];
        report[0] = (u8)best_world;
        memcpy(report + 1, &best_counterfactual_utility, 3);  /* simplified */
        layer_send_up(LAYER_MULTIVERSAL, MSG_COUNTERFACTUAL,
                      report, sizeof(report), PRIO_LOW);
    }
}
