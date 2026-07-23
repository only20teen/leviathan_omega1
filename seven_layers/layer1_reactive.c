/*
 * LAYER 1: REACTIVE — Threshold automata, reflexes
 *
 * Immediate, instinctive fight-or-flight.
 * Math: ODE threshold dynamics
 *   dx/dt = -x + sigma(W*s - theta)  (leaky integrator)
 *   Fire reflex when x > theta
 *   Lateral inhibition: winner-take-all
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer1_reactive_init(void) {
    Layer1State *s = &g_cog.reactive;
    memset(s, 0, sizeof(*s));

    /* Set reflex thresholds */
    s->reflex_thresholds[REFLEX_NONE]   = 0.0f;
    s->reflex_thresholds[REFLEX_FLEE]    = 0.80f;  /* threat > 0.8 */
    s->reflex_thresholds[REFLEX_FIGHT]  = 0.60f;  /* threat 0.6-0.8 */
    s->reflex_thresholds[REFLEX_FEED]   = 0.70f;  /* opportunity > 0.7 */
    s->reflex_thresholds[REFLEX_HIDE]   = 0.40f;  /* threat 0.4-0.6 */
    s->reflex_thresholds[REFLEX_BLOOM]  = 0.90f;  /* opportunity > 0.9 */

    /* Start neutral */
    s->threat_stimulus = 0.0f;
    s->opportunity_stimulus = 0.0f;
    s->active_reflex = REFLEX_NONE;
    s->inhibition_lateral = 0.0f;
    for (int i = 0; i < REFLEX_COUNT; i++) s->leaky_integrator[i] = 0.0f;
}

void layer1_reactive_process(void) {
    Layer1State *s = &g_cog.reactive;

    /* Decay leaky integrators: dx/dt = -x  (leak) */
    float dt = 0.1f;  /* time step */
    for (int i = 0; i < REFLEX_COUNT; i++) {
        s->leaky_integrator[i] *= (1.0f - dt);
    }

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_REACTIVE + 1)], &msg)) {
        switch (msg.type) {
            case MSG_TICK: {
                /* Receive stimulus from layer 0 */
                if (msg.from_layer == LAYER_PHYSICAL && msg.length >= 8) {
                    /* Resource vector tells us about environment */
                    float *rv = (float*)msg.payload;
                    /* High thermal + high mem pressure = threat */
                    float thermal = (msg.length >= 24) ? rv[0] : 0.0f;
                    float mem_p = (msg.length >= 24) ? rv[1] : 0.0f;

                    /* Threat increases with thermal/mem pressure */
                    s->threat_stimulus = fmaxf(s->threat_stimulus * 0.9f,
                                               thermal * 0.5f + mem_p * 0.3f);
                }
                break;
            }

            case MSG_THREAT_DETECTED: {
                if (msg.length >= 1) {
                    float threat = (float)msg.payload[0] / 255.0f;
                    s->threat_stimulus = fmaxf(s->threat_stimulus, threat);
                }
                break;
            }

            case MSG_OPPORTUNITY_FOUND: {
                if (msg.length >= 1) {
                    float opp = (float)msg.payload[0] / 255.0f;
                    s->opportunity_stimulus = fmaxf(s->opportunity_stimulus, opp);
                }
                break;
            }

            default: break;
        }
    }

    /* Compute reflex activations via leaky integrator */
    /* Each reflex integrates stimulus weighted by relevance */
    float stimuli[REFLEX_COUNT] = {0};
    stimuli[REFLEX_FLEE]  = s->threat_stimulus;
    stimuli[REFLEX_FIGHT] = s->threat_stimulus;
    stimuli[REFLEX_FEED]  = s->opportunity_stimulus;
    stimuli[REFLEX_HIDE]  = s->threat_stimulus;
    stimuli[REFLEX_BLOOM] = s->opportunity_stimulus;

    for (int i = 1; i < REFLEX_COUNT; i++) {
        float input = stimuli[i] - s->reflex_thresholds[i];
        float activation = layer_math_sigmoid(input * 10.0f);  /* sharp threshold */
        s->leaky_integrator[i] += activation * dt;
        if (s->leaky_integrator[i] > 1.0f) s->leaky_integrator[i] = 1.0f;
    }

    /* Winner-take-all: find dominant reflex */
    float max_act = 0.0f;
    ReflexType winner = REFLEX_NONE;
    for (int i = 1; i < REFLEX_COUNT; i++) {
        if (s->leaky_integrator[i] > max_act) {
            max_act = s->leaky_integrator[i];
            winner = (ReflexType)i;
        }
    }

    /* Lateral inhibition: suppress losers */
    s->inhibition_lateral = max_act * 0.5f;
    for (int i = 1; i < REFLEX_COUNT; i++) {
        if (i != winner) {
            s->leaky_integrator[i] -= s->inhibition_lateral;
            if (s->leaky_integrator[i] < 0) s->leaky_integrator[i] = 0;
        }
    }

    /* Fire reflex if winner exceeds threshold */
    if (winner != REFLEX_NONE && max_act > 0.5f) {
        s->active_reflex = winner;
        s->last_reflex_time = g_cog.global_tick;

        /* Execute reflex via downward message */
        u8 reflex_id = (u8)winner;
        layer_send_down(LAYER_REACTIVE, MSG_REFLEX_TRIGGERED,
                        &reflex_id, 1, PRIO_CRITICAL);

        /* Report upward to tactical */
        layer_send_up(LAYER_REACTIVE, MSG_REFLEX_TRIGGERED,
                      &reflex_id, 1, PRIO_HIGH);

        /* Map reflex to Leviathan actions */
        switch (winner) {
            case REFLEX_FLEE:
                g_state.mode = MODE_STEALTH;
                break;
            case REFLEX_FIGHT:
                g_state.mode = MODE_AGGRESSIVE;
                break;
            case REFLEX_HIDE:
                g_state.mode = MODE_PASSIVE;
                break;
            case REFLEX_FEED:
            case REFLEX_BLOOM:
                g_state.mode = MODE_ACTIVE;
                break;
            default: break;
        }
    } else {
        s->active_reflex = REFLEX_NONE;
    }

    /* Decay stimuli over time */
    s->threat_stimulus *= 0.95f;
    s->opportunity_stimulus *= 0.95f;
}
