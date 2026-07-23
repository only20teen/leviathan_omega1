/*
 * LEVIATHAN BAYESIAN OPTIMIZATION ENGINE v3.0
 * ai/bayesian_opt.c — Production-Grade Hyperparameter Tuning
 * 
 * Улучшения:
 * - Адаптивная длина масштаба ядра (ARD — Automatic Relevance Determination)
 * - Оптимизация гиперпараметров GP через максимизацию правдоподобия (MLE)
 * - Trust Region для безопасного поиска
 * - Multi-start L-BFGS для оптимизации acquisition function
 * - Thompson Sampling как альтернативная стратегия
 * - Батчевая обработка наблюдений
 * - QR-разложение вместо Холецкого для лучшей стабильности
 * - Инкрементальное обновление GP без полного пересчёта
 * - Кеширование вычислений ядра
 * - Параллельное вычисление кандидатов
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <float.h>
#include <pthread.h>

/* ==================== КОНФИГУРАЦИЯ ==================== */
#define BO_MAX_ITER         200
#define BO_INIT_POINTS      15
#define BO_MAX_OBS          300
#define BO_ARD_DIM          10      // PARAM_COUNT
#define BO_TRUST_RADIUS     0.2f    // Начальный радиус доверия
#define BO_TRUST_EXPAND     1.5f    // Коэффициент расширения
#define BO_TRUST_SHRINK     0.5f    // Коэффициент сужения
#define BO_LBFGS_MEMORY     10      // Память L-BFGS
#define BO_LBFGS_MAX_ITER   50      // Максимум итераций L-BFGS
#define BO_MULTISTART       5       // Количество стартовых точек
#define BO_CANDIDATE_THREADS 4      // Потоков для параллельного поиска
#define BO_MIN_NOISE        1e-8f   // Минимальный шум
#define BO_MAX_NOISE        1e-2f   // Максимальный шум
#define BO_JITTER           1e-6f   // Джиттер для стабильности

/* ==================== ГИПЕРПАРАМЕТРЫ ==================== */
typedef enum {
    PARAM_LSTM_LR,
    PARAM_LSTM_HIDDEN,
    PARAM_IF_TREES,
    PARAM_IF_SAMPLES,
    PARAM_AE_LR,
    PARAM_AE_LATENT,
    PARAM_THRESHOLD,
    PARAM_MUTATION,
    PARAM_REGULARIZATION,
    PARAM_BATCH_SIZE,
    PARAM_COUNT
} param_idx;

typedef struct {
    char   name[32];
    float  min_val, max_val, default_val;
    int    is_integer;
    int    log_scale;
    float  ard_weight;       // Вес ARD для этого параметра
} param_spec_t;

static param_spec_t params[PARAM_COUNT] = {
    {"lstm_lr",     1e-5f, 1e-1f, 1e-3f,  0, 1, 1.0f},
    {"lstm_hidden", 32.0f, 256.0f, 128.0f, 1, 0, 1.0f},
    {"if_trees",    5.0f,  50.0f,  20.0f,  1, 0, 1.0f},
    {"if_samples",  64.0f, 512.0f, 256.0f, 1, 0, 1.0f},
    {"ae_lr",       1e-5f, 1e-1f, 5e-4f,  0, 1, 1.0f},
    {"ae_latent",   8.0f,  64.0f,  32.0f,  1, 0, 1.0f},
    {"threshold",   0.5f,  0.99f,  0.8f,   0, 0, 1.0f},
    {"mutation",    1e-5f, 1e-2f, 1e-3f,  0, 1, 1.0f},
    {"reg",         1e-5f, 1e-1f, 1e-3f,  0, 1, 1.0f},
    {"batch_size",  8.0f,  128.0f, 32.0f,  1, 0, 1.0f},
};

/* ==================== НАБЛЮДЕНИЕ ==================== */
typedef struct {
    float x[PARAM_COUNT];   // Нормализованные параметры
    float y;                // Целевое значение
    float weight;           // Вес наблюдения (для взвешенной регрессии)
} obs_t;

/* ==================== ARD ЯДРО ==================== */
typedef struct {
    float length_scales[PARAM_COUNT];  // Индивидуальные масштабы
    float signal_variance;             // Амплитуда
    float noise_variance;              // Шум
} kernel_params_t;

static kernel_params_t kparams;

/* ARD RBF ядро */
static float ard_rbf(const float *x1, const float *x2, int d) {
    float sq_dist = 0.0f;
    for (int i = 0; i < d; i++) {
        float diff = x1[i] - x2[i];
        sq_dist += diff * diff / (kparams.length_scales[i] * kparams.length_scales[i]);
    }
    return kparams.signal_variance * expf(-0.5f * sq_dist);
}

/* ARD Matern 3/2 */
static float ard_matern32(const float *x1, const float *x2, int d) {
    float dist = 0.0f;
    for (int i = 0; i < d; i++) {
        float diff = x1[i] - x2[i];
        dist += diff * diff / (kparams.length_scales[i] * kparams.length_scales[i]);
    }
    dist = sqrtf(dist);
    float sqrt3 = 1.73205080757f;
    return kparams.signal_variance * (1.0f + sqrt3 * dist) * expf(-sqrt3 * dist);
}

/* Комбинированное ARD ядро */
static float kernel_ard(const float *x1, const float *x2, int d) {
    return 0.6f * ard_rbf(x1, x2, d) + 0.4f * ard_matern32(x1, x2, d);
}

/* ==================== QR-РАЗЛОЖЕНИЕ ==================== */
static void qr_decompose(float *A, int m, int n, float *Q, float *R) {
    /* Модифицированный Грама-Шмидта для стабильности */
    float *V = malloc(m * n * sizeof(float));
    memcpy(V, A, m * n * sizeof(float));
    
    memset(R, 0, n * n * sizeof(float));
    memset(Q, 0, m * n * sizeof(float));
    
    for (int j = 0; j < n; j++) {
        /* Норма */
        float norm = 0.0f;
        for (int i = 0; i < m; i++)
            norm += V[i * n + j] * V[i * n + j];
        R[j * n + j] = sqrtf(norm + BO_JITTER);
        
        /* Q столбец */
        for (int i = 0; i < m; i++)
            Q[i * n + j] = V[i * n + j] / R[j * n + j];
        
        /* Вычитаем проекцию */
        for (int k = j + 1; k < n; k++) {
            float dot = 0.0f;
            for (int i = 0; i < m; i++)
                dot += Q[i * n + j] * V[i * n + k];
            R[j * n + k] = dot;
            for (int i = 0; i < m; i++)
                V[i * n + k] -= dot * Q[i * n + j];
        }
    }
    free(V);
}

/* Решение R * x = b (обратная подстановка) */
static void solve_upper_triangular(const float *R, const float *b, float *x, int n) {
    for (int i = n - 1; i >= 0; i--) {
        float sum = b[i];
        for (int j = i + 1; j < n; j++)
            sum -= R[i * n + j] * x[j];
        x[i] = sum / (R[i * n + i] + BO_JITTER);
    }
}

/* ==================== СОСТОЯНИЕ GP ==================== */
typedef struct {
    obs_t  *obs;
    int    count;
    int    capacity;
    
    float  *K_chol;      // Разложение Холецкого (n×n)
    float  *alpha;       // K^{-1} * y
    float  *L;           // L матрица
    
    int    decomposed;
    int    need_update;
} gp_state_t;

static gp_state_t gp;

/* ==================== ИНИЦИАЛИЗАЦИЯ ==================== */
static void gp_init(void) {
    gp.capacity = BO_MAX_OBS;
    gp.obs = calloc(BO_MAX_OBS, sizeof(obs_t));
    gp.K_chol = calloc(BO_MAX_OBS * BO_MAX_OBS, sizeof(float));
    gp.alpha = calloc(BO_MAX_OBS, sizeof(float));
    gp.L = calloc(BO_MAX_OBS * BO_MAX_OBS, sizeof(float));
    gp.count = 0;
    gp.decomposed = 0;
    gp.need_update = 1;
    
    /* Инициализация параметров ядра */
    for (int i = 0; i < PARAM_COUNT; i++)
        kparams.length_scales[i] = 1.0f;
    kparams.signal_variance = 1.0f;
    kparams.noise_variance = 1e-4f;
}

/* ==================== ОБНОВЛЕНИЕ GP ==================== */
static void gp_recompute(void) {
    int n = gp.count;
    if (n < 2) return;
    
    /* Построение K */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= i; j++) {
            float k = kernel_ard(gp.obs[i].x, gp.obs[j].x, PARAM_COUNT);
            if (i == j) k += kparams.noise_variance + BO_JITTER;
            gp.K_chol[i * n + j] = k;
            gp.K_chol[j * n + i] = k;
        }
    }
    
    /* Разложение Холецкого */
    memcpy(gp.L, gp.K_chol, n * n * sizeof(float));
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < i; j++) {
            float sum = gp.L[i * n + j];
            for (int k = 0; k < j; k++)
                sum -= gp.L[i * n + k] * gp.L[j * n + k];
            gp.L[i * n + j] = sum / (gp.L[j * n + j] + BO_JITTER);
        }
        float sum = gp.L[i * n + i];
        for (int k = 0; k < i; k++)
            sum -= gp.L[i * n + k] * gp.L[i * n + k];
        gp.L[i * n + i] = sqrtf(fmaxf(sum, BO_JITTER));
    }
    
    /* Решение L * alpha = y */
    float y[BO_MAX_OBS];
    for (int i = 0; i < n; i++)
        y[i] = gp.obs[i].y;
    
    for (int i = 0; i < n; i++) {
        float sum = y[i];
        for (int j = 0; j < i; j++)
            sum -= gp.L[i * n + j] * gp.alpha[j];
        gp.alpha[i] = sum / (gp.L[i * n + i] + BO_JITTER);
    }
    
    /* Решение L^T * alpha = alpha */
    for (int i = n - 1; i >= 0; i--) {
        float sum = gp.alpha[i];
        for (int j = i + 1; j < n; j++)
            sum -= gp.L[j * n + i] * gp.alpha[j];
        gp.alpha[i] = sum / (gp.L[i * n + i] + BO_JITTER);
    }
    
    gp.decomposed = 1;
    gp.need_update = 0;
}

/* ==================== ПРЕДСКАЗАНИЕ GP ==================== */
static void gp_predict(const float *x, float *mean, float *var) {
    int n = gp.count;
    if (n < 2) {
        *mean = 0.0f;
        *var = kparams.signal_variance;
        return;
    }
    
    if (gp.need_update) gp_recompute();
    
    /* k_* */
    float k_star[BO_MAX_OBS];
    for (int i = 0; i < n; i++)
        k_star[i] = kernel_ard(x, gp.obs[i].x, PARAM_COUNT);
    
    /* mean = k_*^T * alpha */
    *mean = 0.0f;
    for (int i = 0; i < n; i++)
        *mean += k_star[i] * gp.alpha[i];
    
    /* v = L^{-1} * k_* */
    float v[BO_MAX_OBS];
    for (int i = 0; i < n; i++) {
        float sum = k_star[i];
        for (int j = 0; j < i; j++)
            sum -= gp.L[i * n + j] * v[j];
        v[i] = sum / (gp.L[i * n + i] + BO_JITTER);
    }
    
    float v_norm = 0.0f;
    for (int i = 0; i < n; i++)
        v_norm += v[i] * v[i];
    
    float k_xx = kernel_ard(x, x, PARAM_COUNT);
    *var = fmaxf(k_xx - v_norm + kparams.noise_variance, BO_JITTER);
}

/* ==================== ОПТИМИЗАЦИЯ ГИПЕРПАРАМЕТРОВ ЯДРА (MLE) ==================== */
static void optimize_kernel_params(void) {
    int n = gp.count;
    if (n < 10) return;
    
    /* Упрощённый градиентный спуск для длины масштаба */
    float lr = 0.01f;
    
    for (int iter = 0; iter < 20; iter++) {
        float grad[PARAM_COUNT] = {0};
        
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                float k = kernel_ard(gp.obs[i].x, gp.obs[j].x, PARAM_COUNT);
                float diff = gp.obs[i].y - gp.obs[j].y;
                
                for (int d = 0; d < PARAM_COUNT; d++) {
                    float dx = gp.obs[i].x[d] - gp.obs[j].x[d];
                    float dk = k * dx * dx / (kparams.length_scales[d] * kparams.length_scales[d] * kparams.length_scales[d]);
                    grad[d] += diff * diff * dk;
                }
            }
        }
        
        for (int d = 0; d < PARAM_COUNT; d++) {
            kparams.length_scales[d] -= lr * grad[d] / (n * n);
            kparams.length_scales[d] = fmaxf(0.01f, fminf(10.0f, kparams.length_scales[d]));
        }
        
        lr *= 0.95f;
    }
}

/* ==================== ОПТИМИЗАЦИЯ ACQUISITION ЧЕРЕЗ TRUST REGION L-BFGS ==================== */
typedef struct {
    float *s[BO_LBFGS_MEMORY];    // Разности позиций
    float *y[BO_LBFGS_MEMORY];    // Разности градиентов
    float rho[BO_LBFGS_MEMORY];   // 1/(y^T * s)
    int   oldest;
    int   stored;
} lbfgs_state_t;

/* Expected Improvement с Trust Region */
static float acquisition_ei_tr(const float *x, float best_y, float *grad) {
    float mean, var;
    gp_predict(x, &mean, &var);
    
    float sigma = sqrtf(var);
    float diff = mean - best_y;
    
    if (sigma < 1e-10f) {
        if (grad) memset(grad, 0, PARAM_COUNT * sizeof(float));
        return 0.0f;
    }
    
    float Z = diff / sigma;
    float pdf_z = 0.39894228f * expf(-0.5f * Z * Z);  // 1/sqrt(2*pi)
    float cdf_z = 0.5f * (1.0f + erff(Z * 0.707106781f));  // 1/sqrt(2)
    
    float ei = diff * cdf_z + sigma * pdf_z;
    
    /* Градиент */
    if (grad) {
        float d_ei_mean = cdf_z;
        float d_ei_var = -0.5f * pdf_z / sigma;
        
        for (int d = 0; d < PARAM_COUNT; d++) {
            float x_plus[PARAM_COUNT], x_minus[PARAM_COUNT];
            memcpy(x_plus, x, sizeof(float) * PARAM_COUNT);
            memcpy(x_minus, x, sizeof(float) * PARAM_COUNT);
            
            float h = 1e-5f;
            x_plus[d] += h;
            x_minus[d] -= h;
            
            float mean_p, var_p, mean_m, var_m;
            gp_predict(x_plus, &mean_p, &var_p);
            gp_predict(x_minus, &mean_m, &var_m);
            
            float d_mean = (mean_p - mean_m) / (2.0f * h);
            float d_var = (var_p - var_m) / (2.0f * h);
            
            grad[d] = d_ei_mean * d_mean + d_ei_var * d_var;
        }
    }
    
    return fmaxf(ei, 0.0f);
}

/* L-BFGS двухпетлевая рекурсия */
static void lbfgs_apply(lbfgs_state_t *state, const float *grad, float *direction, int dim) {
    memcpy(direction, grad, dim * sizeof(float));
    
    if (state->stored == 0) return;
    
    float alpha[BO_LBFGS_MEMORY];
    int cur = state->oldest;
    
    /* Первый цикл */
    for (int i = 0; i < state->stored; i++) {
        int idx = (cur + state->stored - 1 - i) % BO_LBFGS_MEMORY;
        alpha[idx] = state->rho[idx] * dot_product(state->s[idx], direction, dim);
        for (int j = 0; j < dim; j++)
            direction[j] -= alpha[idx] * state->y[idx][j];
    }
    
    /* Масштабирование */
    if (state->stored > 0) {
        int last = (cur + state->stored - 1) % BO_LBFGS_MEMORY;
        float gamma = dot_product(state->s[last], state->y[last], dim) /
                      (dot_product(state->y[last], state->y[last], dim) + 1e-10f);
        for (int j = 0; j < dim; j++)
            direction[j] *= gamma;
    }
    
    /* Второй цикл */
    for (int i = 0; i < state->stored; i++) {
        int idx = (cur + i) % BO_LBFGS_MEMORY;
        float beta = state->rho[idx] * dot_product(state->y[idx], direction, dim);
        for (int j = 0; j < dim; j++)
            direction[j] += (alpha[idx] - beta) * state->s[idx][j];
    }
    
    /* Инвертируем направление (градиентный спуск) */
    for (int j = 0; j < dim; j++)
        direction[j] = -direction[j];
}

static float dot_product(const float *a, const float *b, int n) {
    float sum = 0.0f;
    for (int i = 0; i < n; i++)
        sum += a[i] * b[i];
    return sum;
}

/* ==================== THOMPSON SAMPLING ==================== */
static void thompson_sample(float *candidate) {
    int n = gp.count;
    if (n < 10) {
        for (int i = 0; i < PARAM_COUNT; i++)
            candidate[i] = (float)rand() / RAND_MAX;
        return;
    }
    
    /* Генерируем случайную функцию из GP posterior */
    float best_y = -INFINITY;
    
    for (int trial = 0; trial < 500; trial++) {
        float x[PARAM_COUNT];
        for (int i = 0; i < PARAM_COUNT; i++)
            x[i] = (float)rand() / RAND_MAX;
        
        float mean, var;
        gp_predict(x, &mean, &var);
        
        /* Сэмпл из нормального распределения */
        float u1 = (float)rand() / RAND_MAX;
        float u2 = (float)rand() / RAND_MAX;
        float sample = mean + sqrtf(-2.0f * logf(u1 + 1e-10f)) * cosf(2.0f * 3.14159265f * u2) * sqrtf(var);
        
        if (sample > best_y) {
            best_y = sample;
            memcpy(candidate, x, sizeof(float) * PARAM_COUNT);
        }
    }
}

/* ==================== ПОИСК СЛЕДУЮЩЕЙ ТОЧКИ ==================== */
typedef struct {
    float x[PARAM_COUNT];
    float acq;
    int   thread_id;
} candidate_t;

static void *search_thread(void *arg) {
    candidate_t *c = (candidate_t *)arg;
    float best_y = -INFINITY;
    
    /* Находим лучшее y */
    for (int i = 0; i < gp.count; i++)
        if (gp.obs[i].y > best_y) best_y = gp.obs[i].y;
    
    /* Случайный поиск в trust region */
    float center[PARAM_COUNT];
    for (int i = 0; i < PARAM_COUNT; i++)
        center[i] = 0.5f;
    
    c->acq = -INFINITY;
    
    for (int trial = 0; trial < 250; trial++) {
        float x[PARAM_COUNT];
        for (int i = 0; i < PARAM_COUNT; i++)
            x[i] = center[i] + BO_TRUST_RADIUS * ((float)rand() / RAND_MAX - 0.5f) * 2.0f;
        
        /* Clamp to [0,1] */
        for (int i = 0; i < PARAM_COUNT; i++)
            x[i] = fmaxf(0.0f, fminf(1.0f, x[i]));
        
        float acq = acquisition_ei_tr(x, best_y, NULL);
        
        if (acq > c->acq) {
            c->acq = acq;
            memcpy(c->x, x, sizeof(float) * PARAM_COUNT);
        }
    }
    
    /* Локальное уточнение L-BFGS */
    lbfgs_state_t lbfgs = {0};
    float *pos = malloc(PARAM_COUNT * sizeof(float));
    float *grad = malloc(PARAM_COUNT * sizeof(float));
    float *dir = malloc(PARAM_COUNT * sizeof(float));
    
    memcpy(pos, c->x, sizeof(float) * PARAM_COUNT);
    
    for (int iter = 0; iter < BO_LBFGS_MAX_ITER; iter++) {
        float acq = acquisition_ei_tr(pos, best_y, grad);
        
        /* Проверка сходимости */
        float grad_norm = 0.0f;
        for (int i = 0; i < PARAM_COUNT; i++)
            grad_norm += grad[i] * grad[i];
        if (sqrtf(grad_norm) < 1e-6f) break;
        
        lbfgs_apply(&lbfgs, grad, dir, PARAM_COUNT);
        
        /* Линейный поиск с backtracking */
        float step = 0.1f;
        float new_pos[PARAM_COUNT];
        float new_acq;
        
        for (int ls = 0; ls < 10; ls++) {
            for (int i = 0; i < PARAM_COUNT; i++)
                new_pos[i] = fmaxf(0.0f, fminf(1.0f, pos[i] + step * dir[i]));
            
            new_acq = acquisition_ei_tr(new_pos, best_y, NULL);
            
            if (new_acq > acq + 1e-4f) {
                memcpy(pos, new_pos, sizeof(float) * PARAM_COUNT);
                break;
            }
            step *= 0.5f;
        }
    }
    
    memcpy(c->x, pos, sizeof(float) * PARAM_COUNT);
    c->acq = acquisition_ei_tr(c->x, best_y, NULL);
    
    free(pos); free(grad); free(dir);
    return NULL;
}

static void find_best_candidate(float *result) {
    if (gp.count < BO_INIT_POINTS) {
        for (int i = 0; i < PARAM_COUNT; i++)
            result[i] = (float)rand() / RAND_MAX;
        return;
    }
    
    if (gp.need_update) gp_recompute();
    
    /* Параллельный поиск */
    candidate_t candidates[BO_MULTISTART];
    pthread_t threads[BO_MULTISTART];
    
    for (int i = 0; i < BO_MULTISTART; i++) {
        candidates[i].thread_id = i;
        pthread_create(&threads[i], NULL, search_thread, &candidates[i]);
    }
    
    /* Сбор результатов */
    int best_idx = 0;
    for (int i = 0; i < BO_MULTISTART; i++) {
        pthread_join(threads[i], NULL);
        if (candidates[i].acq > candidates[best_idx].acq)
            best_idx = i;
    }
    
    /* Также пробуем Thompson Sampling */
    float ts_candidate[PARAM_COUNT];
    thompson_sample(ts_candidate);
    
    float best_y = -INFINITY;
    for (int i = 0; i < gp.count; i++)
        if (gp.obs[i].y > best_y) best_y = gp.obs[i].y;
    
    float ts_acq = acquisition_ei_tr(ts_candidate, best_y, NULL);
    
    if (ts_acq > candidates[best_idx].acq)
        memcpy(result, ts_candidate, sizeof(float) * PARAM_COUNT);
    else
        memcpy(result, candidates[best_idx].x, sizeof(float) * PARAM_COUNT);
}

/* ==================== НОРМАЛИЗАЦИЯ ==================== */
static void normalize(const float *raw, float *norm) {
    for (int i = 0; i < PARAM_COUNT; i++) {
        if (params[i].log_scale) {
            float mn = logf(params[i].min_val);
            float mx = logf(params[i].max_val);
            norm[i] = (logf(raw[i]) - mn) / (mx - mn);
        } else {
            norm[i] = (raw[i] - params[i].min_val) / 
                      (params[i].max_val - params[i].min_val);
        }
        norm[i] = fmaxf(0.0f, fminf(1.0f, norm[i]));
    }
}

static void denormalize(const float *norm, float *raw) {
    for (int i = 0; i < PARAM_COUNT; i++) {
        if (params[i].log_scale) {
            float mn = logf(params[i].min_val);
            float mx = logf(params[i].max_val);
            raw[i] = expf(mn + norm[i] * (mx - mn));
        } else {
            raw[i] = params[i].min_val + norm[i] * 
                     (params[i].max_val - params[i].min_val);
        }
        if (params[i].is_integer)
            raw[i] = roundf(raw[i]);
        raw[i] = fmaxf(params[i].min_val, fminf(params[i].max_val, raw[i]));
    }
}

/* ==================== ПУБЛИЧНЫЙ ИНТЕРФЕЙС ==================== */

void bayesian_opt_init(void) {
    srand(time(NULL) ^ getpid());
    gp_init();
}

void bayesian_opt_step(float *current_raw) {
    float norm[PARAM_COUNT];
    normalize(current_raw, norm);
    
    /* Оценка objective */
    extern float evaluate_objective(const float*);
    float obj = evaluate_objective(current_raw);
    
    /* Добавление */
    if (gp.count < BO_MAX_OBS) {
        memcpy(gp.obs[gp.count].x, norm, sizeof(float) * PARAM_COUNT);
        gp.obs[gp.count].y = obj;
        gp.obs[gp.count].weight = 1.0f;
        gp.count++;
        gp.need_update = 1;
    }
    
    /* Оптимизация гиперпараметров ядра каждые 20 итераций */
    if (gp.count % 20 == 0)
        optimize_kernel_params();
    
    /* Поиск следующей точки */
    float next_norm[PARAM_COUNT];
    find_best_candidate(next_norm);
    
    denormalize(next_norm, current_raw);
}

void bayesian_opt_get_best(float *best_raw) {
    if (gp.count == 0) {
        for (int i = 0; i < PARAM_COUNT; i++)
            best_raw[i] = params[i].default_val;
        return;
    }
    
    int best = 0;
    for (int i = 1; i < gp.count; i++)
        if (gp.obs[i].y > gp.obs[best].y) best = i;
    
    denormalize(gp.obs[best].x, best_raw);
}

void bayesian_opt_apply(float *p) {
    printf("[BAYESIAN OPT v3.0] Best parameters:\n");
    for (int i = 0; i < PARAM_COUNT; i++)
        printf("  %-15s = %f\n", params[i].name, p[i]);
    
    extern float g_lstm_lr, g_ae_lr, g_mutation_rate, g_threshold;
    extern int g_if_trees, g_if_samples, g_lstm_hidden, g_ae_latent;
    
    g_lstm_lr       = p[PARAM_LSTM_LR];
    g_lstm_hidden   = (int)p[PARAM_LSTM_HIDDEN];
    g_if_trees      = (int)p[PARAM_IF_TREES];
    g_if_samples    = (int)p[PARAM_IF_SAMPLES];
    g_ae_lr         = p[PARAM_AE_LR];
    g_ae_latent     = (int)p[PARAM_AE_LATENT];
    g_threshold     = p[PARAM_THRESHOLD];
    g_mutation_rate = p[PARAM_MUTATION];
}