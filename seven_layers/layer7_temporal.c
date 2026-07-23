/*
 * LAYER 7: TEMPORAL — Kalman filter, Granger causality
 *
 * Time-aware planning. Causal reasoning. Predictions.
 * Math:
 *   Kalman filter: x_hat(t|t) = x_hat(t|t-1) + K(t) * [z(t) - H * x_hat(t|t-1)]
 *   Granger causality: X causes Y if past X improves prediction of Y
 *   History: sliding window of recent state trajectory
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer7_temporal_init(void) {
    Layer7State *s = &g_cog.temporal;
    memset(s, 0, sizeof(*s));

    /* Kalman state: 16-dimensional (matches system state vector) */
    s->kalman_state[0] = g_state.threat_level;
    s->kalman_state[1] = g_state.opsec_level;
    s->kalman_state[2] = (float)g_state.mode;
    s->kalman_state[3] = g_cog.physical.cpu_load;

    /* Initialize covariance to identity * 0.1 (mild uncertainty) */
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 16; j++) {
            s->kalman_covar[i][j] = (i == j) ? 0.1f : 0.0f;
        }
        s->kalman_gain[i][i] = 0.5f;
    }

    s->prediction_horizon = 60.0f;  /* 60 seconds ahead */

    /* Causal graph: zero initially */
    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 16; j++)
            s->causal_graph[i][j] = 0.0f;

    s->timeline_length = 0;
    for (u32 i = 0; i < 256; i++) s->history[i] = 0.0f;
}

void layer7_temporal_process(void) {
    Layer7State *s = &g_cog.temporal;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_TEMPORAL + 1)], &msg)) {
        switch (msg.type) {
            case MSG_PATTERN_FOUND: {
                /* Patterns from layer 6 inform predictions */
                break;
            }
            default: break;
        }
    }

    /* Measurement: current system state */
    float z[16] = {
        g_state.threat_level,
        g_state.opsec_level,
        (float)g_state.mode,
        g_cog.physical.cpu_load,
        g_cog.physical.mem_pressure,
        g_cog.physical.thermal_state,
        g_cog.reactive.threat_stimulus,
        g_cog.reactive.opportunity_stimulus,
        (float)g_cog.reactive.active_reflex,
        g_cog.tactical.last_reward,
        g_cog.strategic.risk_tolerance,
        g_cog.conscious.phi,
        g_cog.conscious.metacognition,
        g_cog.conscious.awareness_level,
        g_cog.collective.consensus_value,
        0.0f
    };

    /* Kalman filter predict step:
     * x_pred = F * x_hat (state transition, F = identity for now)
     * P_pred = F * P * F^T + Q (process noise, Q = 0.01 * I) */
    float x_pred[16];
    for (int i = 0; i < 16; i++) {
        x_pred[i] = s->kalman_state[i];  /* F = identity */
        s->kalman_covar[i][i] += 0.01f;   /* process noise */
    }

    /* Kalman update step:
     * Innovation: y = z - H * x_pred (H = identity)
     * Kalman gain: K = P_pred * H^T * (H * P_pred * H^T + R)^-1
     *   R = measurement noise (0.05 * I)
     * x_hat = x_pred + K * y
     * P = (I - K * H) * P_pred */
    for (int i = 0; i < 16; i++) {
        float innovation = z[i] - x_pred[i];
        float P = s->kalman_covar[i][i];
        float R = 0.05f;
        float K = P / (P + R);  /* simplified diagonal Kalman gain */
        s->kalman_gain[i][i] = K;

        s->kalman_state[i] = x_pred[i] + K * innovation;
        s->kalman_covar[i][i] = (1.0f - K) * P;
    }

    /* Update history trajectory */
    if (s->timeline_length < 256) {
        s->history[s->timeline_length] = s->kalman_state[0];  /* threat level trajectory */
        s->timeline_length++;
    } else {
        /* Shift history */
        for (u32 i = 0; i < 255; i++) s->history[i] = s->history[i + 1];
        s->history[255] = s->kalman_state[0];
    }

    /* Granger causality: does X (e.g., cpu_load) cause Y (e.g., threat_level)?
     * Simplified: compute cross-correlation lag */
    if (s->timeline_length > 32) {
        /* For each pair of state components, update causal weight */
        /* G(i->j) = correlation(z_i(t-1), z_j(t)) - correlation(z_j(t-1), z_j(t)) */
        /* If past X improves prediction of Y, G > 0 */
        float lag_corr = 0.0f;
        float autocorr = 0.0f;
        u32 window = (s->timeline_length > 32) ? 32 : s->timeline_length;

        /* Compute cross-correlation between threat and cpu_load */
        for (u32 t = 1; t < window; t++) {
            /* Simplified: use history (threat trajectory) only */
            lag_corr += s->history[t - 1] * z[3];  /* past threat * current cpu */
            autocorr += s->history[t - 1] * s->history[t];  /* autocorrelation */
        }
        if (window > 1) {
            lag_corr /= (float)(window - 1);
            autocorr /= (float)(window - 1);
        }

        /* Causal influence: threat -> cpu_load */
        if (autocorr > 1e-10f) {
            s->causal_graph[0][3] = lag_corr / autocorr;
        }
    }

    /* Predict future state (simple linear extrapolation) */
    float predicted_threat = s->kalman_state[0];
    float threat_velocity = 0.0f;
    if (s->timeline_length > 2) {
        threat_velocity = s->history[s->timeline_length - 1] -
                          s->history[s->timeline_length - 2];
    }
    predicted_threat += threat_velocity * (s->prediction_horizon / 60.0f);
    if (predicted_threat < 0.0f) predicted_threat = 0.0f;
    if (predicted_threat > 1.0f) predicted_threat = 1.0f;

    /* Report prediction upward */
    u8 report[4];
    report[0] = (u8)(predicted_threat * 255.0f);
    report[1] = (u8)(s->kalman_state[0] * 255.0f);  /* current estimate */
    report[2] = (u8)(s->kalman_covar[0][0] * 255.0f);  /* uncertainty */
    report[3] = (u8)(fminf(1.0f, fabsf(threat_velocity) * 10.0f) * 255.0f);
    layer_send_up(LAYER_TEMPORAL, MSG_PREDICTION,
                  report, sizeof(report), PRIO_NORMAL);

    /* If threat is rising, alert downward */
    if (threat_velocity > 0.02f && predicted_threat > 0.5f) {
        u8 alert = (u8)(predicted_threat * 255.0f);
        layer_send_down(LAYER_TEMPORAL, MSG_THREAT_DETECTED,
                        &alert, 1, PRIO_HIGH);
    }
}
