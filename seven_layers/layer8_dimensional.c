/*
 * LAYER 8: DIMENSIONAL — Category theory, cross-domain analogy
 *
 * Maps patterns from one domain to another.
 * Math: Functors, natural transformations
 *   F: C -> D maps objects and morphisms preserving structure
 *   Yoneda: an object is determined by all relationships to it
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer8_dimensional_init(void) {
    Layer8State *s = &g_cog.dimensional;
    memset(s, 0, sizeof(*s));

    s->source_category = 0;  /* security operations */
    s->target_category = 1;  /* biological systems */
    s->functor_strength = 0.0f;
    s->analogy_confidence = 0.0f;
    s->mappings_active = 0;

    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 16; j++)
            s->morphism_weights[i][j] = 0.0f;
}

void layer8_dimensional_process(void) {
    Layer8State *s = &g_cog.dimensional;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_DIMENSIONAL + 1)], &msg)) {
        switch (msg.type) {
            case MSG_PREDICTION: {
                /* Temporal predictions feed cross-domain mapping */
                break;
            }
            default: break;
        }
    }

    /* Build morphism weights from lower-layer state */
    /* Source category = system states, target = abstract operations */
    float source[16] = {
        g_state.threat_level, g_state.opsec_level,
        (float)g_state.mode, g_cog.physical.cpu_load,
        g_cog.reactive.threat_stimulus, g_cog.reactive.opportunity_stimulus,
        g_cog.tactical.last_reward, g_cog.strategic.risk_tolerance,
        g_cog.conscious.phi, g_cog.conscious.metacognition,
        g_cog.collective.consensus_value, 0,0,0,0,0
    };

    float target[16] = {0};
    /* Target: biological analogs (immune response, replication, etc.) */
    target[0] = g_state.threat_level;           /* pathogen detected */
    target[1] = g_state.opsec_level;            /* immune strength */
    target[2] = (float)g_state.mode / 5.0f;     /* response level */
    target[3] = g_cog.physical.cpu_load;        /* metabolic rate */
    target[4] = g_cog.reactive.threat_stimulus; /* inflammation */
    target[5] = g_cog.reactive.opportunity_stimulus; /* resource availability */

    /* Compute functor strength: how well does the mapping preserve structure? */
    /* Measured as normalized dot product of source and target */
    float dot = 0.0f;
    float norm_s = 0.0f, norm_t = 0.0f;
    for (int i = 0; i < 16; i++) {
        dot += source[i] * target[i];
        norm_s += source[i] * source[i];
        norm_t += target[i] * target[i];
    }
    norm_s = sqrtf(norm_s);
    norm_t = sqrtf(norm_t);
    if (norm_s > 1e-10f && norm_t > 1e-10f) {
        s->functor_strength = fabsf(dot) / (norm_s * norm_t);
    }

    /* Analogy confidence: functor strength * consistency of morphisms */
    float consistency = 0.0f;
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 16; j++) {
            /* Morphism preservation: if source[i]->source[j] then target[i]->target[j] */
            float s_diff = source[i] - source[j];
            float t_diff = target[i] - target[j];
            /* Consistent if signs agree */
            if (fabsf(s_diff) > 0.01f && fabsf(t_diff) > 0.01f) {
                if ((s_diff > 0) == (t_diff > 0)) consistency += 1.0f;
                else consistency -= 1.0f;
            }
            s->morphism_weights[i][j] = s_diff * t_diff;
        }
    }
    s->analogy_confidence = fmaxf(0.0f, consistency / (16.0f * 16.0f));
    s->mappings_active = (s->analogy_confidence > 0.3f) ? 1 : 0;

    /* Report analogy upward */
    u8 report[3];
    report[0] = (u8)(s->functor_strength * 255.0f);
    report[1] = (u8)(s->analogy_confidence * 255.0f);
    report[2] = (u8)s->mappings_active;
    layer_send_up(LAYER_DIMENSIONAL, MSG_ANALOGY,
                  report, sizeof(report), PRIO_LOW);
}
