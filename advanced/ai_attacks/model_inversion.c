/*
 * LEVIATHAN — MODEL INVERSION ATTACK (AI)
 * Reconstructs an input x* that produces a target output y* from a target
 * classifier. We approximate the model with a small toy MLP and run gradient
 * ascent over the input to maximize P(y* | x) — the inversion reconstructs
 * a member of the training distribution that the model associates with y*.
 *
 * Classic attack against face-recognition systems (Fredrikson 2015):
 * given the model, recover the original face image from a class label.
 */

#include "../include/advanced.h>
#include <string.h>
#include <math.h>

#define LV_MI_DIM     64           /* input feature dim */
#define LV_MI_HIDDEN  32           /* hidden layer dim   */
#define LV_MI_CLASSES 8
#define LV_MI_STEPS   1024
#define LV_MI_LR      0.01f

static float W1[LV_MI_HIDDEN][LV_MI_DIM];
static float b1[LV_MI_HIDDEN];
static float W2[LV_MI_CLASSES][LV_MI_HIDDEN];
static float b2[LV_MI_CLASSES];

static void mi_init_model(void) {
    for (u32 h = 0; h < LV_MI_HIDDEN; h++)
        for (u32 d = 0; d < LV_MI_DIM; d++)
            W1[h][d] = ((f32)((h * 31 + d) % 17) - 8.5f) * 0.05f;
    for (u32 h = 0; h < LV_MI_HIDDEN; h++) b1[h] = ((f32)(h % 5) - 2.0f) * 0.1f;
    for (u32 c = 0; c < LV_MI_CLASSES; c++)
        for (u32 h = 0; h < LV_MI_HIDDEN; h++)
            W2[c][h] = ((f32)((c * 11 + h) % 13) - 6.5f) * 0.05f;
    for (u32 c = 0; c < LV_MI_CLASSES; c++) b2[c] = 0.0f;
}

static void mi_forward(const float *x, float *logits, float *hidden) {
    for (u32 h = 0; h < LV_MI_HIDDEN; h++) {
        float acc = b1[h];
        for (u32 d = 0; d < LV_MI_DIM; d++) acc += W1[h][d] * x[d];
        hidden[h] = (acc > 0.0f) ? acc : 0.0f;     /* ReLU */
    }
    for (u32 c = 0; c < LV_MI_CLASSES; c++) {
        float acc = b2[c];
        for (u32 h = 0; h < LV_MI_HIDDEN; h++) acc += W2[c][h] * hidden[h];
        logits[c] = acc;
    }
}

static void mi_softmax(const float *logits, float *probs) {
    float max = logits[0];
    for (u32 c = 1; c < LV_MI_CLASSES; c++) if (logits[c] > max) max = logits[c];
    float sum = 0.0f;
    for (u32 c = 0; c < LV_MI_CLASSES; c++) {
        probs[c] = expf(logits[c] - max);
        sum += probs[c];
    }
    for (u32 c = 0; c < LV_MI_CLASSES; c++) probs[c] /= sum;
}

void ad_model_inversion(void) {
    mi_init_model();

    /* Target label: recover an input the model classifies as class 0. */
    u32 target = 0;

    float x[LV_MI_DIM];
    for (u32 d = 0; d < LV_MI_DIM; d++) x[d] = 0.01f * ((f32)(d % 7) - 3.0f);

    for (u32 step = 0; step < LV_MI_STEPS; step++) {
        float logits[LV_MI_CLASSES], hidden[LV_MI_HIDDEN], probs[LV_MI_CLASSES];
        mi_forward(x, logits, hidden);
        mi_softmax(logits, probs);

        /* Gradient ascent: maximize prob[target].
         * d prob[y] / d x[d] = prob[y] * (W2[y,:] . ReLU'(z1) * W1[:,d]). */
        float grad[LV_MI_DIM] = {0};
        for (u32 h = 0; h < LV_MI_HIDDEN; h++) {
            if (hidden[h] <= 0.0f) continue;
            float delta_contribution = probs[target] * W2[target][h];
            for (u32 d = 0; d < LV_MI_DIM; d++) {
                grad[d] += delta_contribution * W1[h][d];
            }
        }
        for (u32 d = 0; d < LV_MI_DIM; d++) {
            x[d] += LV_MI_LR * grad[d];
            if (x[d] > 1.0f)  x[d] = 1.0f;
            if (x[d] < -1.0f) x[d] = -1.0f;
        }
    }

    /* Measure success: did the recovered input get classified as target? */
    float logits[LV_MI_CLASSES], hidden[LV_MI_HIDDEN], probs[LV_MI_CLASSES];
    mi_forward(x, logits, hidden);
    mi_softmax(logits, probs);
    u32 argmax = 0;
    for (u32 c = 1; c < LV_MI_CLASSES; c++) if (probs[c] > probs[argmax]) argmax = c;
    if (argmax == target && probs[target] > 0.5f) {
        g_state.ai_confidence = probs[target];
    }
}
