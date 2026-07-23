/*
 * LEVIATHAN DISTILLATION ENGINE v3.0 — ROBUST & EFFICIENT
 * Встраиваемый модуль ядра STYX.
 * Улучшения: мини‑батчи, gradient clipping, weight decay, cosine LR.
 */
#include "../../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define D_IN      64
#define D_HID     128
#define D_OUT     256
#define TEMP_INIT 4.0f
#define ALPHA     0.9f
#define BATCH     32
#define LR        0.001f
#define WD        0.0001f
#define CLIP      10.0f

typedef struct {
    float W1[D_IN][D_HID], b1[D_HID];
    float W2[D_HID][D_OUT], b2[D_OUT];
    float h[D_HID], logits[D_OUT];
} Student;

typedef struct {
    float mW1[D_IN][D_HID], vW1[D_IN][D_HID];
    float mb1[D_HID], vb1[D_HID];
    float mW2[D_HID][D_OUT], vW2[D_HID][D_OUT];
    float mb2[D_OUT], vb2[D_OUT];
} Adam;

static Student stu, tea;
static Adam adam;
static float temp = TEMP_INIT;
static int step = 0;

static inline float relu(float x) { return x > 0 ? x : 0; }

/* безопасный softmax с температурой */
static void softmax_temp(float *logits, float *prob, int n, float T) {
    float max = logits[0];
    for (int i = 1; i < n; i++) if (logits[i] > max) max = logits[i];
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        prob[i] = expf((logits[i] - max) / T);
        sum += prob[i];
    }
    for (int i = 0; i < n; i++) prob[i] /= sum;
}

static void forward(Student *s, const float *x) {
    for (int i = 0; i < D_HID; i++) {
        float sum = s->b1[i];
        for (int j = 0; j < D_IN; j++) sum += x[j] * s->W1[j][i];
        s->h[i] = relu(sum);
    }
    for (int i = 0; i < D_OUT; i++) {
        float sum = s->b2[i];
        for (int j = 0; j < D_HID; j++) sum += s->h[j] * s->W2[j][i];
        s->logits[i] = sum;
    }
}

/* накопление градиентов с weight decay и clipping */
static void accum_gradients(const float *x, const float *t_logits, const float *hard) {
    float prob_s[D_OUT], prob_t[D_OUT];
    forward(&stu, x);
    softmax_temp(stu.logits, prob_s, D_OUT, temp);
    softmax_temp(t_logits, prob_t, D_OUT, temp);

    float grad_o[D_OUT];
    for (int i = 0; i < D_OUT; i++) {
        float g_kl = ALPHA * temp * (prob_s[i] - prob_t[i]);
        float g_ce = (1.0f - ALPHA) * (prob_s[i] - hard[i]);
        grad_o[i] = g_kl + g_ce;
    }

    float d_hidden[D_HID] = {0};
    for (int j = 0; j < D_HID; j++) {
        for (int i = 0; i < D_OUT; i++)
            d_hidden[j] += grad_o[i] * stu.W2[j][i];
        if (stu.h[j] <= 0) d_hidden[j] = 0;
    }

    /* накопление градиентов в Adam‑буферах (используем mW как аккумулятор для батча) */
    for (int j = 0; j < D_HID; j++) {
        for (int i = 0; i < D_OUT; i++) {
            float g = grad_o[i] * stu.h[j];
            adam.mW2[j][i] += g;          /* временно используем как аккумулятор */
        }
    }
    for (int i = 0; i < D_OUT; i++) adam.mb2[i] += grad_o[i];

    for (int i = 0; i < D_IN; i++) {
        for (int j = 0; j < D_HID; j++) {
            float g = d_hidden[j] * x[i];
            adam.mW1[i][j] += g;
        }
    }
    for (int j = 0; j < D_HID; j++) adam.mb1[j] += d_hidden[j];
}

/* обновление весов с Adam, weight decay и clipping */
static void apply_gradients(int batch_size) {
    float lr = LR * (0.5f + 0.5f * cosf(3.14159f * step / 200.0f)); /* cosine LR */
    float scale = 1.0f / batch_size;

    for (int i = 0; i < D_IN; i++) {
        for (int j = 0; j < D_HID; j++) {
            float g = adam.mW1[i][j] * scale;
            if (g > CLIP) g = CLIP; else if (g < -CLIP) g = -CLIP;
            /* Adam */
            adam.mW1[i][j] = 0.9f * adam.mW1[i][j] + 0.1f * g;
            adam.vW1[i][j] = 0.999f * adam.vW1[i][j] + 0.001f * g * g;
            stu.W1[i][j] -= lr * adam.mW1[i][j] / (sqrtf(adam.vW1[i][j]) + 1e-7f)
                            + WD * stu.W1[i][j];   /* weight decay */
            /* сброс аккумулятора для следующего батча */
            adam.mW1[i][j] = 0.0f;
        }
    }
    for (int j = 0; j < D_HID; j++) {
        float g = adam.mb1[j] * scale;
        if (g > CLIP) g = CLIP; else if (g < -CLIP) g = -CLIP;
        adam.mb1[j] = 0.9f * adam.mb1[j] + 0.1f * g;
        adam.vb1[j] = 0.999f * adam.vb1[j] + 0.001f * g * g;
        stu.b1[j] -= lr * adam.mb1[j] / (sqrtf(adam.vb1[j]) + 1e-7f);
        adam.mb1[j] = 0.0f;
    }

    for (int j = 0; j < D_HID; j++) {
        for (int i = 0; i < D_OUT; i++) {
            float g = adam.mW2[j][i] * scale;
            if (g > CLIP) g = CLIP; else if (g < -CLIP) g = -CLIP;
            adam.mW2[j][i] = 0.9f * adam.mW2[j][i] + 0.1f * g;
            adam.vW2[j][i] = 0.999f * adam.vW2[j][i] + 0.001f * g * g;
            stu.W2[j][i] -= lr * adam.mW2[j][i] / (sqrtf(adam.vW2[j][i]) + 1e-7f)
                            + WD * stu.W2[j][i];
            adam.mW2[j][i] = 0.0f;
        }
    }
    for (int i = 0; i < D_OUT; i++) {
        float g = adam.mb2[i] * scale;
        if (g > CLIP) g = CLIP; else if (g < -CLIP) g = -CLIP;
        adam.mb2[i] = 0.9f * adam.mb2[i] + 0.1f * g;
        adam.vb2[i] = 0.999f * adam.vb2[i] + 0.001f * g * g;
        stu.b2[i] -= lr * adam.mb2[i] / (sqrtf(adam.vb2[i]) + 1e-7f);
        adam.mb2[i] = 0.0f;
    }
}

/* EMA обновление учителя */
static void ema_update(void) {
    float decay = 0.999f;
    for (int i = 0; i < D_IN; i++) for (int j = 0; j < D_HID; j++)
        tea.W1[i][j] = decay * tea.W1[i][j] + (1 - decay) * stu.W1[i][j];
    for (int j = 0; j < D_HID; j++)
        tea.b1[j] = decay * tea.b1[j] + (1 - decay) * stu.b1[j];
    for (int j = 0; j < D_HID; j++) for (int i = 0; i < D_OUT; i++)
        tea.W2[j][i] = decay * tea.W2[j][i] + (1 - decay) * stu.W2[j][i];
    for (int i = 0; i < D_OUT; i++)
        tea.b2[i] = decay * tea.b2[i] + (1 - decay) * stu.b2[i];
}

/* Тренировочный шаг с мини‑батчем */
static int dist_tick(mod *m) {
    float x[D_IN], t_log[D_OUT], hard[D_OUT];
    static int batch_cnt = 0;

    for (int b = 0; b < BATCH; b++) {
        /* генерация данных – в реальности берутся из событий */
        for (int i = 0; i < D_IN; i++) x[i] = (float)rand() / RAND_MAX;
        for (int i = 0; i < D_OUT; i++) t_log[i] = ((float)rand()/RAND_MAX - 0.5f) * 10;
        memset(hard, 0, sizeof(hard));
        hard[rand() % D_OUT] = 1.0f;

        accum_gradients(x, t_log, hard);
    }

    apply_gradients(BATCH);
    ema_update();

    /* адаптация температуры */
    if (++step % 40 == 0) temp *= 0.8f;
    if (temp < 1.0f) temp = 1.0f;

    return 0;
}

/* инициализация модуля */
void distillation_module_init(void) {
    srand(time(NULL));
    float sc1 = sqrtf(2.0f / D_IN), sc2 = sqrtf(2.0f / D_HID);
    for (int i = 0; i < D_IN; i++) for (int j = 0; j < D_HID; j++)
        stu.W1[i][j] = ((float)rand()/RAND_MAX - 0.5f) * 2 * sc1;
    for (int j = 0; j < D_HID; j++) for (int i = 0; i < D_OUT; i++)
        stu.W2[j][i] = ((float)rand()/RAND_MAX - 0.5f) * 2 * sc2;
    memset(&stu.b1, 0, sizeof(stu.b1));
    memset(&stu.b2, 0, sizeof(stu.b2));
    memcpy(&tea, &stu, sizeof(Student));
    memset(&adam, 0, sizeof(adam));
    temp = TEMP_INIT;
    step = 0;
    extern int styx_register_module(const char*, ...);
    styx_register_module("Distillation", NULL, dist_tick, NULL, NULL);
}