/*
 * LAYER 11: OMEGA — Fixed-point convergence
 *
 * Terminal convergence. Theoretical endpoint.
 * Math: Brouwer fixed-point theorem
 *   Every continuous f: D -> D has a fixed point x* where f(x*) = x*
 *   Convergence: lim_{n->inf} f^n(x) = x*
 *   Distance: ||x - x*|| (L2 norm)
 *   The attractor of the entire cognitive stack
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer11_omega_init(void) {
    Layer11State *s = &g_cog.omega;
    memset(s, 0, sizeof(*s));

    /* Initialize fixed point estimate from current system state */
    s->fixed_point[0] = g_state.threat_level;
    s->fixed_point[1] = g_state.opsec_level;
    s->fixed_point[2] = (float)g_state.mode / 5.0f;
    s->fixed_point[3] = g_cog.physical.cpu_load;
    for (int i = 4; i < LAYER_MAX_STATE; i++) s->fixed_point[i] = 0.0f;

    s->convergence_rate = 0.0f;
    s->distance_to_omega = 1e30f;
    s->converged = 0;
    s->iterations = 0;
    for (int i = 0; i < 32; i++)
        for (int j = 0; j < LAYER_MAX_STATE; j++)
            s->trajectory[i][j] = 0.0f;
}

void layer11_omega_process(void) {
    Layer11State *s = &g_cog.omega;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_OMEGA + 1)], &msg)) {
        switch (msg.type) {
            case MSG_VOID_GENERATE: break;
            default: break;
        }
    }

    /* Current system state vector */
    float current[LAYER_MAX_STATE] = {0};
    current[0] = g_state.threat_level;
    current[1] = g_state.opsec_level;
    current[2] = (float)g_state.mode / 5.0f;
    current[3] = g_cog.physical.cpu_load;
    current[4] = g_cog.physical.mem_pressure;
    current[5] = g_cog.reactive.threat_stimulus;
    current[6] = g_cog.reactive.opportunity_stimulus;
    current[7] = g_cog.tactical.last_reward;
    current[8] = g_cog.strategic.risk_tolerance;
    current[9] = g_cog.conscious.phi;
    current[10] = g_cog.conscious.metacognition;
    current[11] = g_cog.conscious.awareness_level;
    current[12] = g_cog.collective.consensus_value;
    current[13] = g_cog.temporal.kalman_state[0];  /* predicted threat */
    current[14] = (float)g_cog.reactive.active_reflex / (float)REFLEX_COUNT;
    current[15] = g_cog.dimensional.functor_strength;

    /* Shift trajectory history */
    for (int t = 31; t > 0; t--) {
        for (int i = 0; i < LAYER_MAX_STATE; i++) {
            s->trajectory[t][i] = s->trajectory[t-1][i];
        }
    }
    for (int i = 0; i < LAYER_MAX_STATE; i++) {
        s->trajectory[0][i] = current[i];
    }

    /* Update fixed point estimate via exponential moving average */
    /* x* = alpha * current + (1-alpha) * x*_prev */
    float alpha = 0.02f;  /* slow learning rate for stability */
    for (int i = 0; i < LAYER_MAX_STATE; i++) {
        s->fixed_point[i] = alpha * current[i] + (1.0f - alpha) * s->fixed_point[i];
    }

    /* Compute distance to omega: ||current - x*|| */
    float dist = 0.0f;
    for (int i = 0; i < LAYER_MAX_STATE; i++) {
        float diff = current[i] - s->fixed_point[i];
        dist += diff * diff;
    }
    dist = sqrtf(dist / LAYER_MAX_STATE);

    /* Convergence rate: how much distance decreased since last tick */
    static float prev_dist = 1e30f;
    s->convergence_rate = (prev_dist - dist) / fmaxf(prev_dist, 1e-10f);
    prev_dist = dist;

    s->distance_to_omega = dist;
    s->iterations++;

    /* Check convergence: if distance is small and stable */
    if (dist < 0.05f && fabsf(s->convergence_rate) < 0.01f) {
        s->converged = 1;
        layer_broadcast(LAYER_OMEGA, MSG_OMEGA_CONVERGE,
                        (const u8*)s->fixed_point, 32, PRIO_NORMAL);
    } else {
        s->converged = 0;
    }
}
