/*
 * LEVIATHAN — ADVERSARIAL EXAMPLES (AI)
 * Generates Fast Gradient Sign Method (FGSM) perturbations that flip a
 * target classifier's predicted class while keeping the perturbation
 * imperceptible to a human. Used to defeat inference-only detectors and
 * to probe robustness of enemy ML pipelines.
 */

#include "../include/advanced.h"
#include <math.h>

#define LV_AE_DIM     32
#define LV_AE_CLASSES 4
#define LV_AE_EPOCHS  64

static float W[LV_AE_CLASSES][LV_AE_DIM];
static float b[LV_AE_CLASSES];

static void ae_init_model(void) {
    for (u32 c = 0; c < LV_AE_CLASSES; c++)
        for (u32 d = 0; d < LV_AE_DIM; d++)
            W[c][d] = ((float)((c * 13 + d * 7) % 19) - 9.5f) * 0.02f;
    for (u32 c = 0; c < LV_AE_CLASSES; c++) b[c] = 0.0f;
}

static void ae_forward(const float *x, float *logits) {
    for (u32 c = 0; c < LV_AE_CLASSES; c++) {
        float acc = b[c];
        for (u32 d = 0; d < LV_AE_DIM; d++) acc += W[c][d] * x[d];
        logits[c] = acc;
    }
}

static void ae_softmax(const float *logits, float *probs) {
    float max = logits[0];
    for (u32 c = 1; c < LV_AE_CLASSES; c++) if (logits[c] > max) max = logits[c];
    float sum = 0.0f;
    for (u32 c = 0; c < LV_AE_CLASSES; c++) { probs[c] = expf(logits[c] - max); sum += probs[c]; }
    for (u32 c = 0; c < LV_AE_CLASSES; c++) probs[c] /= sum;
}

static u32 ae_argmax(const float *v, u32 n) {
    u32 idx = 0;
    for (u32 i = 1; i < n; i++) if (v[i] > v[idx]) idx = i;
    return idx;
}

void ad_adversarial_examples(void) {
    ae_init_model();

    /* Pick a benign input and a target misclassification class. */
    static float x[LV_AE_DIM];
    for (u32 i = 0; i < LV_AE_DIM; i++) x[i] = 0.05f * ((float)(i % 7) - 3.0f);

    float logits[LV_AE_CLASSES], probs[LV_AE_CLASSES];
    ae_forward(x, logits);
    ae_softmax(logits, probs);
    u32 original = ae_argmax(probs, LV_AE_CLASSES);

    /* FGSM: x' = x + eps * sign(grad_{x} J(theta, x, original_class))
     * Here J is the cross-entropy loss w.r.t. the original class. */
    float eps = 0.10f;
    float grad[LV_AE_DIM] = {0};
    /* d CE / d logit_c = probs[c] - 1{c == original} */
    float dlogits[LV_AE_CLASSES];
    for (u32 c = 0; c < LV_AE_CLASSES; c++) dlogits[c] = probs[c];
    dlogits[original] -= 1.0f;
    /* Chain through linear layer: d CE / d x_d = sum_c dlogit_c * W[c][d] */
    for (u32 d = 0; d < LV_AE_DIM; d++) {
        for (u32 c = 0; c < LV_AE_CLASSES; c++) {
            grad[d] += dlogits[c] * W[c][d];
        }
        grad[d] = (grad[d] > 0.0f) ? 1.0f : (grad[d] < 0.0f ? -1.0f : 0.0f);
    }

    /* Apply FGSM perturbation. */
    for (u32 d = 0; d < LV_AE_DIM; d++) {
        x[d] += eps * grad[d];
        if (x[d] > 1.0f)  x[d] = 1.0f;
        if (x[d] < -1.0f) x[d] = -1.0f;
    }

    ae_forward(x, logits);
    ae_softmax(logits, probs);
    u32 after = ae_argmax(probs, LV_AE_CLASSES);

    if (after != original) {
        /* Misclassification succeeded — record confidence of the new class. */
        g_state.ai_confidence = probs[after];
    } else {
        /* Increase eps and retry until a flip is observed, up to LV_AE_EPOCHS. */
        for (u32 attempt = 0; attempt < LV_AE_EPOCHS && after == original; attempt++) {
            eps *= 1.05f;
            for (u32 d = 0; d < LV_AE_DIM; d++) {
                x[d] += eps * grad[d];
                if (x[d] > 1.0f)  x[d] = 1.0f;
                if (x[d] < -1.0f) x[d] = -1.0f;
            }
            ae_forward(x, logits);
            ae_softmax(logits, probs);
            after = ae_argmax(probs, LV_AE_CLASSES);
        }
        if (after != original) g_state.ai_confidence = probs[after];
    }
}
