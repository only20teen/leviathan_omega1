/*
 * LAYER 4: CONSCIOUSNESS — IIT, self-model, metacognition
 *
 * The system observes itself.
 * Math: Integrated Information Theory (IIT)
 *   Phi = min over bipartitions of I(X;Y)
 *   High Phi = conscious, Low Phi = automated
 *   Self-model: S(t) = f(S(t-1), O(t))  recursive self-observation
 *   Strange loop: self-model contains model of self-model
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer4_consciousness_init(void) {
    Layer4State *s = &g_cog.conscious;
    memset(s, 0, sizeof(*s));

    s->phi = 0.0f;
    s->metacognition = 0.5f;
    s->attention_focus = 0.0f;
    s->awareness_level = 0.3f;
    s->introspection_count = 0;

    /* Initialize self-model with current system state */
    s->self_model[0] = g_state.threat_level;
    s->self_model[1] = g_state.opsec_level;
    s->self_model[2] = (float)g_state.mode / (float)MODE_DESTRUCTION;
    s->self_model[3] = (float)g_state.is_edr_present;
    s->self_model[4] = (float)g_state.is_debugged;
    s->self_model[5] = (float)g_state.is_vm;
    s->self_model[6] = (float)g_state.is_sandbox;
    s->self_model[7] = g_cog.physical.cpu_load;
    s->self_model[8] = g_cog.physical.mem_pressure;
    s->self_model[9] = g_cog.physical.thermal_state;

    for (int i = 10; i < LAYER_MAX_STATE; i++) s->self_model[i] = 0.0f;

    /* Zero self-model history (recursive self-models) */
    for (int h = 0; h < 8; h++)
        for (int i = 0; i < LAYER_MAX_STATE; i++)
            s->self_model_history[h][i] = 0.0f;
}

/* Compute mutual information I(X;Y) between two halves of the state */
static float compute_mutual_info(const float *state, u32 n) {
    /* Approximate I(X;Y) = H(X) + H(Y) - H(X,Y)
     * where X = first half, Y = second half of state vector
     * H = Shannon entropy of the normalized vector */
    u32 half = n / 2;

    /* Normalize first half as probability distribution */
    float hx = layer_math_entropy(state, half);
    float hy = layer_math_entropy(state + half, half);

    /* Joint entropy ≈ entropy of full vector */
    float hxy = layer_math_entropy(state, n);

    /* I(X;Y) = H(X) + H(Y) - H(X,Y) */
    float mi = hx + hy - hxy;
    if (mi < 0.0f) mi = 0.0f;  /* clamp */
    return mi;
}

/* Compute Phi = minimum mutual information across bipartitions */
static float compute_phi(const float *state, u32 n) {
    float min_mi = 1e30f;

    /* Try a few bipartition patterns */
    /* Bipartition 1: first half vs second half */
    float mi = compute_mutual_info(state, n);
    if (mi < min_mi) min_mi = mi;

    /* Bipartition 2: even indices vs odd indices */
    float even[16], odd[16];
    u32 e = 0, o = 0;
    for (u32 i = 0; i < n && i < 32; i++) {
        if (i % 2 == 0) even[e++] = state[i];
        else odd[o++] = state[i];
    }
    if (e > 0 && o > 0) {
        float he = layer_math_entropy(even, e);
        float ho = layer_math_entropy(odd, o);
        /* Joint: concatenate and compute entropy */
        float joint[32];
        for (u32 i = 0; i < e; i++) joint[i] = even[i];
        for (u32 i = 0; i < o; i++) joint[e + i] = odd[i];
        float hj = layer_math_entropy(joint, e + o);
        float mi2 = he + ho - hj;
        if (mi2 < min_mi && mi2 >= 0) min_mi = mi2;
    }

    /* Bipartition 3: first quarter vs rest */
    u32 q = n / 4;
    if (q > 0) {
        float hq = layer_math_entropy(state, q);
        float hr = layer_math_entropy(state + q, n - q);
        float hqr = layer_math_entropy(state, n);
        float mi3 = hq + hr - hqr;
        if (mi3 < min_mi && mi3 >= 0) min_mi = mi3;
    }

    if (min_mi > 1e30f) min_mi = 0.0f;
    return min_mi;
}

void layer4_consciousness_process(void) {
    Layer4State *s = &g_cog.conscious;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_CONSCIOUS + 1)], &msg)) {
        switch (msg.type) {
            case MSG_TICK: break;
            case MSG_STRATEGY_UPDATE: {
                /* Update awareness from strategic reports */
                if (msg.length >= 1) s->attention_focus = (float)msg.payload[0] / 255.0f;
                break;
            }
            case MSG_THREAT_DETECTED: {
                s->awareness_level = fminf(1.0f, s->awareness_level + 0.2f);
                break;
            }
            default: break;
        }
    }

    /* Update self-model from all lower layers */
    s->self_model[0] = g_state.threat_level;
    s->self_model[1] = g_state.opsec_level;
    s->self_model[2] = (float)g_state.mode / (float)MODE_DESTRUCTION;
    s->self_model[3] = (float)g_state.is_edr_present;
    s->self_model[4] = (float)g_state.is_debugged;
    s->self_model[5] = (float)g_state.is_vm;
    s->self_model[6] = (float)g_state.is_sandbox;
    s->self_model[7] = g_cog.physical.cpu_load;
    s->self_model[8] = g_cog.physical.mem_pressure;
    s->self_model[9] = g_cog.physical.thermal_state;
    s->self_model[10] = g_cog.reactive.threat_stimulus;
    s->self_model[11] = g_cog.reactive.opportunity_stimulus;
    s->self_model[12] = (float)g_cog.reactive.active_reflex / (float)REFLEX_COUNT;
    s->self_model[13] = g_cog.tactical.last_reward;
    s->self_model[14] = g_cog.strategic.risk_tolerance;
    s->self_model[15] = g_cog.strategic.minimax_value;

    /* Shift self-model history (strange loop: model of model of model...) */
    for (int h = 7; h > 0; h--) {
        memcpy(s->self_model_history[h], s->self_model_history[h-1],
               sizeof(float) * LAYER_MAX_STATE);
    }
    memcpy(s->self_model_history[0], s->self_model,
           sizeof(float) * LAYER_MAX_STATE);

    s->introspection_count++;

    /* Compute Phi (integrated information) */
    s->phi = compute_phi(s->self_model, LAYER_MAX_STATE);

    /* Metacognition: confidence = how well the self-model predicts actual state */
    float prediction_error = 0.0f;
    if (s->introspection_count > 1) {
        for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
            float diff = s->self_model[i] - s->self_model_history[0][i];
            prediction_error += diff * diff;
        }
        prediction_error = sqrtf(prediction_error / LAYER_MAX_STATE);
    }
    s->metacognition = 1.0f - fminf(1.0f, prediction_error * 2.0f);

    /* Awareness level: rises with Phi, falls without stimulation */
    if (s->phi > 0.5f) {
        s->awareness_level = fminf(1.0f, s->awareness_level + 0.01f);
    } else {
        s->awareness_level = fmaxf(0.1f, s->awareness_level - 0.005f);
    }

    /* Update g_state.ai_confidence with metacognition */
    g_state.ai_confidence = s->metacognition;

    /* Report upward */
    u8 report[3];
    report[0] = (u8)(s->phi * 255.0f);
    report[1] = (u8)(s->metacognition * 255.0f);
    report[2] = (u8)(s->awareness_level * 255.0f);
    layer_send_up(LAYER_CONSCIOUS, MSG_AWARENESS_CHANGE,
                  report, sizeof(report), PRIO_NORMAL);
}
