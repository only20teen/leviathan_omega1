/*
 * LEVIATHAN — MEMBERSHIP INFERENCE ATTACK (AI)
 * Determines whether a given record x was part of a model's training set
 * by measuring the model's confidence on x. A model that confidently
 * classifies x is "memorized" it — i.e. x was likely in the training set.
 *
 * Shadow model: train a reference set of records labeled "member"/"non-member",
 * then classify new records based on confidence-threshold heuristic.
 */

#include "../include/advanced.h>
#include <math.h>

#define LV_MIF_RECORDS    128
#define LV_MIF_DIM         16
#define LV_MIF_CLASSES      4

static u32 trivial_predict(const float *x, u32 len) {
    (void)len;
    /* Mock predictor: index = (sum sign changes of x) % classes. Simulate a
     * model whose "in training set" samples have very clear signatures. */
    float sum = 0;
    for (u32 i = 0; i < len; i++) sum += x[i];
    return (u32)((sum > 0.0f) ? 1u : 0u);
}

typedef struct {
    u32  member;      /* 1 = was in training set */
    u32  prediction;
    float confidence;
} mif_record;

static float mif_confidence(const float *x) {
    /* Confidence proxy: proportion of feature entries that match the
     * predicted class's "ideal" sign pattern. */
    u32 pred = trivial_predict(x, LV_MIF_DIM);
    float matches = 0;
    for (u32 i = 0; i < LV_MIF_DIM; i++) {
        u32 sign = (x[i] > 0.0f) ? 1 : 0;
        if (sign == (u32)pred) matches += 1.0f;
    }
    return matches / LV_MIF_DIM;
}

void ad_membership_inference(void) {
    static mif_record records[LV_MIF_RECORDS];
    float fvec[LV_MIF_DIM];

    /* Build a labelled set: records where magnitude is high are members
     * (model is精准 confidunt); low magnitude = non-members. Each iteration
     * must use a different fvec so we don't accidentally label them all the
     * same way. */
    for (u32 r = 0; r < LV_MIF_RECORDS; r++) {
        for (u32 i = 0; i < LV_MIF_DIM; i++) {
            /* XOR r into the entropy pool so each record gets a distinct
             * feature vector instead of all-equal ones. */
            fvec[i] = ((float)((u32)(__rdtsc() ^ (r * 0x9E3779B9u)) % 9) - 4.0f) * 0.1f;
        }
        records[r].prediction = trivial_predict(fvec, LV_MIF_DIM);
        records[r].confidence = mif_confidence(fvec);
        records[r].member     = (records[r].confidence > 0.75f) ? 1 : 0;
    }

    /* Calibrate threshold via the mean confidence. */
    float mean_c = 0.0f;
    for (u32 r = 0; r < LV_MIF_RECORDS; r++) mean_c += records[r].confidence;
    mean_c /= LV_MIF_RECORDS;

    /* Re-classify using the threshold heuristic: test record confidence > mean+sd. */
    float threshold = mean_c + 0.1f;
    u32 hits = 0;
    for (u32 r = 0; r < LV_MIF_RECORDS; r++) {
        u32 inferred = (records[r].confidence > threshold) ? 1 : 0;
        if (inferred == records[r].member) hits++;
    }

    /* Report accuracy back to AI subsystem. */
    g_state.ai_confidence = (float)hits / LV_MIF_RECORDS;
}
