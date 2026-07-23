/*
 * LEVIATHAN — SHARED LAYER MATH
 *
 * Vector, matrix, entropy, and activation functions
 * shared across all cognitive layers.
 *
 * All pure C math — no external libraries.
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

/* ═══════ Vector Operations ═══════ */

float layer_math_dot(const float *a, const float *b, u32 n) {
    float s = 0.0f;
    for (u32 i = 0; i < n; i++) s += a[i] * b[i];
    return s;
}

void layer_math_matvec(const float *M, const float *v, float *out, u32 rows, u32 cols) {
    for (u32 i = 0; i < rows; i++) {
        float s = 0.0f;
        for (u32 j = 0; j < cols; j++) {
            s += M[i * cols + j] * v[j];
        }
        out[i] = s;
    }
}

float layer_math_l2norm(const float *a, u32 n) {
    float s = 0.0f;
    for (u32 i = 0; i < n; i++) s += a[i] * a[i];
    return sqrtf(s);
}

void layer_math_normalize(float *v, u32 n) {
    float norm = layer_math_l2norm(v, n);
    if (norm < 1e-10f) return;
    for (u32 i = 0; i < n; i++) v[i] /= norm;
}

void layer_math_softmax(float *v, u32 n) {
    float maxval = v[0];
    for (u32 i = 1; i < n; i++) if (v[i] > maxval) maxval = v[i];

    float sum = 0.0f;
    for (u32 i = 0; i < n; i++) {
        v[i] = expf(v[i] - maxval);
        sum += v[i];
    }
    if (sum < 1e-10f) return;
    for (u32 i = 0; i < n; i++) v[i] /= sum;
}

float layer_math_median(float *v, u32 n) {
    if (n == 0) return 0.0f;
    /* Simple sort (n is small, ≤ 512) */
    for (u32 i = 0; i < n; i++) {
        for (u32 j = i + 1; j < n; j++) {
            if (v[j] < v[i]) { float t = v[i]; v[i] = v[j]; v[j] = t; }
        }
    }
    if (n % 2 == 0) return (v[n/2 - 1] + v[n/2]) / 2.0f;
    return v[n / 2];
}

/* ═══════ Activation Functions ═══════ */

float layer_math_sigmoid(float x) {
    if (x > 40.0f) return 1.0f;
    if (x < -40.0f) return 0.0f;
    return 1.0f / (1.0f + expf(-x));
}

float layer_math_relu(float x) {
    return (x > 0.0f) ? x : 0.0f;
}

/* ═══════ Information Theory ═══════ */

float layer_math_entropy(const float *p, u32 n) {
    float h = 0.0f;
    for (u32 i = 0; i < n; i++) {
        if (p[i] > 1e-10f) {
            h -= p[i] * log2f(p[i]);
        }
    }
    return h;
}

/* ═══════ Integration helpers ═══════ */

void layer_integration_init(void) {
    cognitive_stack_init();
}

void layer_integration_tick(void) {
    cognitive_stack_tick();
}
