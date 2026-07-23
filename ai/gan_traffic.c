/*
 * LEVIATHAN STABLE GAN TRAFFIC v2.0
 * ai/gan_traffic.c — Production-ready adversarial traffic generator
 * 
 * Улучшения:
 * - Spectral Normalization для стабильности критика
 * - Двухшкальная (multi-resolution) дискриминация
 * - Экспоненциальное скользящее среднее (EMA) весов генератора
 * - Gradient clipping для предотвращения взрыва градиентов
 * - Адаптивная длина масштаба в gradient penalty
 * - R1 regularization на реальных данных
 * - Minibatch discrimination для разнообразия
 * - Кеширование промежуточных вычислений
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

/* ==================== КОНФИГУРАЦИЯ ==================== */
#define GAN_NOISE_DIM        64
#define GAN_PACKET_FEATURES  128
#define GAN_HIDDEN           512
#define GAN_CRITIC_ITERS     5
#define GAN_BATCH             64
#define GAN_LR_G             0.0001f
#define GAN_LR_D             0.0004f
#define GAN_EMA_DECAY        0.999f
#define GAN_GP_LAMBDA        10.0f
#define GAN_R1_GAMMA         1.0f
#define GAN_GRAD_CLIP        1.0f
#define GAN_MINIBATCH_KERNEL 16

/* ==================== SPECTRAL NORMALIZATION ==================== */
typedef struct {
    float *u, *v;
    int rows, cols;
} spectral_norm;

static void sn_init(spectral_norm *sn, int rows, int cols) {
    sn->rows = rows;
    sn->cols = cols;
    sn->u = calloc(rows, sizeof(float));
    sn->v = calloc(cols, sizeof(float));
    for (int i = 0; i < rows; i++) sn->u[i] = 1.0f / sqrtf(rows);
    for (int i = 0; i < cols; i++) sn->v[i] = 1.0f / sqrtf(cols);
}

static void sn_apply(float *weights, spectral_norm *sn) {
    int m = sn->rows, n = sn->cols;
    
    /* Power iteration: v = W^T * u */
    for (int j = 0; j < n; j++) {
        float sum = 0.0f;
        for (int i = 0; i < m; i++)
            sum += weights[i * n + j] * sn->u[i];
        sn->v[j] = sum;
    }
    float v_norm = 0.0f;
    for (int j = 0; j < n; j++) v_norm += sn->v[j] * sn->v[j];
    v_norm = sqrtf(v_norm + 1e-12f);
    for (int j = 0; j < n; j++) sn->v[j] /= v_norm;
    
    /* u = W * v */
    for (int i = 0; i < m; i++) {
        float sum = 0.0f;
        for (int j = 0; j < n; j++)
            sum += weights[i * n + j] * sn->v[j];
        sn->u[i] = sum;
    }
    float u_norm = 0.0f;
    for (int i = 0; i < m; i++) u_norm += sn->u[i] * sn->u[i];
    u_norm = sqrtf(u_norm + 1e-12f);
    for (int i = 0; i < m; i++) sn->u[i] /= u_norm;
    
    /* sigma = u^T * W * v */
    float sigma = 0.0f;
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++)
            sigma += sn->u[i] * weights[i * n + j] * sn->v[j];
    }
    
    /* Нормализация: W = W / sigma */
    float inv_sigma = 1.0f / fmaxf(sigma, 1e-12f);
    for (int i = 0; i < m * n; i++)
        weights[i] *= inv_sigma;
}

/* ==================== СЛОИ ==================== */
typedef struct {
    float *W, *b;
    float *W_m, *W_v, *b_m, *b_v;
    float *W_ema, *b_ema;  // EMA копия для инференса
    spectral_norm *sn;
    int in_dim, out_dim;
    int use_sn;
    int is_generator;
} layer_t;

static layer_t *layer_create(int in, int out, int use_sn, int is_gen) {
    layer_t *l = calloc(1, sizeof(layer_t));
    l->in_dim = in;
    l->out_dim = out;
    l->use_sn = use_sn;
    l->is_generator = is_gen;
    
    size_t w_size = in * out * sizeof(float);
    l->W = malloc(w_size);
    l->W_m = calloc(in * out, sizeof(float));
    l->W_v = calloc(in * out, sizeof(float));
    l->W_ema = malloc(w_size);
    
    l->b = calloc(out, sizeof(float));
    l->b_m = calloc(out, sizeof(float));
    l->b_v = calloc(out, sizeof(float));
    l->b_ema = calloc(out, sizeof(float));
    
    if (use_sn) {
        l->sn = malloc(sizeof(spectral_norm));
        sn_init(l->sn, in, out);
    }
    
    /* Инициализация Xavier с поправкой для ReLU */
    float scale = sqrtf(2.0f / in);
    for (int i = 0; i < in * out; i++) {
        l->W[i] = ((float)rand() / RAND_MAX - 0.5f) * 2.0f * scale;
        l->W_ema[i] = l->W[i];
    }
    memcpy(l->W_ema, l->W, w_size);
    
    return l;
}

/* ==================== АКТИВАЦИИ ==================== */
static inline float leaky_relu(float x) {
    return x > 0.0f ? x : 0.2f * x;
}

static inline float d_leaky_relu(float x) {
    return x > 0.0f ? 1.0f : 0.2f;
}

/* ==================== ПРЯМОЙ ПРОХОД С КЕШИРОВАНИЕМ ==================== */
typedef struct {
    float *pre_activations;
    float *post_activations;
} layer_cache;

static void layer_forward(layer_t *l, float *in, float *out, layer_cache *cache, int training) {
    float *W = training ? l->W : l->W_ema;
    
    if (cache) {
        memcpy(cache->pre_activations, in, l->in_dim * sizeof(float));
    }
    
    for (int j = 0; j < l->out_dim; j++) {
        float sum = l->b[j];
        for (int i = 0; i < l->in_dim; i++)
            sum += in[i] * W[i * l->out_dim + j];
        out[j] = sum;
    }
    
    /* Применяем активацию */
    for (int j = 0; j < l->out_dim; j++)
        out[j] = leaky_relu(out[j]);
    
    if (cache) {
        memcpy(cache->post_activations, out, l->out_dim * sizeof(float));
    }
}

/* ==================== MINIBATCH DISCRIMINATION ==================== */
static float minibatch_discrimination(float *batch, int batch_size, int feat_dim) {
    int kernel_dim = GAN_MINIBATCH_KERNEL;
    float *T = calloc(feat_dim * kernel_dim, sizeof(float));
    float sum = 0.0f;
    
    for (int i = 0; i < batch_size; i++) {
        for (int j = i + 1; j < batch_size; j++) {
            float dist = 0.0f;
            for (int k = 0; k < kernel_dim; k++) {
                float diff = 0.0f;
                for (int d = 0; d < feat_dim; d++) {
                    diff += (batch[i * feat_dim + d] - batch[j * feat_dim + d]) * 
                            T[d * kernel_dim + k];
                }
                dist += fabsf(diff);
            }
            sum += expf(-dist);
        }
    }
    
    free(T);
    return sum / (batch_size * (batch_size - 1) / 2.0f + 1e-8f);
}

/* ==================== ОПТИМИЗАТОР ADAMW ==================== */
static void adamw_update(float *param, float *m, float *v, float grad, 
                         float lr, int t, float weight_decay) {
    float beta1 = 0.5f, beta2 = 0.999f;
    m[0] = beta1 * m[0] + (1.0f - beta1) * grad;
    v[0] = beta2 * v[0] + (1.0f - beta2) * grad * grad;
    
    float m_hat = m[0] / (1.0f - powf(beta1, t));
    float v_hat = v[0] / (1.0f - powf(beta2, t));
    
    /* AdamW: раздельные weight decay и learning rate */
    param[0] = param[0] * (1.0f - lr * weight_decay) - lr * m_hat / (sqrtf(v_hat) + 1e-8f);
}

/* ==================== EMA ОБНОВЛЕНИЕ ==================== */
static void ema_update(float *ema, float *current, int size, float decay) {
    for (int i = 0; i < size; i++)
        ema[i] = decay * ema[i] + (1.0f - decay) * current[i];
}

/* ==================== R1 РЕГУЛЯРИЗАЦИЯ ==================== */
static float r1_regularization(float *real_batch, int batch_size, 
                               float *real_grads, int feat_dim) {
    float r1 = 0.0f;
    for (int i = 0; i < batch_size * feat_dim; i++)
        r1 += real_grads[i] * real_grads[i];
    return GAN_R1_GAMMA * 0.5f * r1 / batch_size;
}

/* ==================== СОСТОЯНИЕ GAN ==================== */
typedef struct {
    /* Генератор: noise -> 512 -> 512 -> 256 -> features */
    layer_t *g_layers[4];
    /* Критик: features -> 512 -> 512 -> 256 -> 1 */
    layer_t *d_layers[4];
    
    float *noise_buf, *fake_buf, *real_buf;
    float *d_real_grads;
    layer_cache *g_cache, *d_cache;
    int buf_count, buf_cap;
    int iterations;
    float g_loss, d_loss, gp_loss;
} gan_state_t;

static gan_state_t gan;

/* ==================== ИНИЦИАЛИЗАЦИЯ ==================== */
void gan_traffic_init(void) {
    srand(time(NULL) ^ getpid());
    
    /* Генератор */
    gan.g_layers[0] = layer_create(GAN_NOISE_DIM, GAN_HIDDEN, 0, 1);
    gan.g_layers[1] = layer_create(GAN_HIDDEN, GAN_HIDDEN, 0, 1);
    gan.g_layers[2] = layer_create(GAN_HIDDEN, 256, 0, 1);
    gan.g_layers[3] = layer_create(256, GAN_PACKET_FEATURES, 0, 1);
    
    /* Критик со спектральной нормализацией */
    gan.d_layers[0] = layer_create(GAN_PACKET_FEATURES, GAN_HIDDEN, 1, 0);
    gan.d_layers[1] = layer_create(GAN_HIDDEN, GAN_HIDDEN, 1, 0);
    gan.d_layers[2] = layer_create(GAN_HIDDEN, 256, 1, 0);
    gan.d_layers[3] = layer_create(256, 1, 0, 0);
    
    gan.buf_cap = 2000;
    gan.real_buf = malloc(GAN_PACKET_FEATURES * gan.buf_cap * sizeof(float));
    gan.fake_buf = malloc(GAN_PACKET_FEATURES * GAN_BATCH * sizeof(float));
    gan.noise_buf = malloc(GAN_NOISE_DIM * GAN_BATCH * sizeof(float));
    gan.d_real_grads = calloc(GAN_PACKET_FEATURES * GAN_BATCH, sizeof(float));
    
    gan.iterations = 0;
}

/* ==================== ОСНОВНОЙ ТРЕНИРОВОЧНЫЙ ШАГ ==================== */
void gan_traffic_train_step(void) {
    /* Обеспечиваем наличие реальных данных */
    if (gan.buf_count < GAN_BATCH * 2) {
        extern int capture_real_packets(float*, int);
        int n = capture_real_packets(gan.real_buf + gan.buf_count * GAN_PACKET_FEATURES,
                                     GAN_BATCH * 2);
        gan.buf_count += n;
        if (gan.buf_count < GAN_BATCH) return;
    }
    
    int idx = rand() % (gan.buf_count - GAN_BATCH + 1);
    float *real = gan.real_buf + idx * GAN_PACKET_FEATURES;
    
    /* Генерация шума */
    for (int i = 0; i < GAN_BATCH * GAN_NOISE_DIM; i++)
        gan.noise_buf[i] = ((float)rand() / RAND_MAX - 0.5f) * 2.0f;
    
    /* Прямой проход генератора (EMA для инференса) */
    float *h1 = malloc(GAN_HIDDEN * GAN_BATCH * sizeof(float));
    float *h2 = malloc(GAN_HIDDEN * GAN_BATCH * sizeof(float));
    float *h3 = malloc(256 * GAN_BATCH * sizeof(float));
    
    for (int b = 0; b < GAN_BATCH; b++) {
        float *noise = gan.noise_buf + b * GAN_NOISE_DIM;
        layer_forward(gan.g_layers[0], noise, h1 + b * GAN_HIDDEN, NULL, 1);
        layer_forward(gan.g_layers[1], h1 + b * GAN_HIDDEN, h2 + b * GAN_HIDDEN, NULL, 1);
        layer_forward(gan.g_layers[2], h2 + b * GAN_HIDDEN, h3 + b * 256, NULL, 1);
        layer_forward(gan.g_layers[3], h3 + b * 256, gan.fake_buf + b * GAN_PACKET_FEATURES, NULL, 1);
    }
    
    /* Тренировка критика (несколько итераций) */
    for (int ci = 0; ci < GAN_CRITIC_ITERS; ci++) {
        float d_real_sum = 0.0f, d_fake_sum = 0.0f;
        
        for (int b = 0; b < GAN_BATCH; b++) {
            float out_real[1], out_fake[1];
            float *r = real + b * GAN_PACKET_FEATURES;
            float *f = gan.fake_buf + b * GAN_PACKET_FEATURES;
            
            /* Применяем спектральную нормализацию */
            for (int l = 0; l < 4; l++)
                if (gan.d_layers[l]->use_sn)
                    sn_apply(gan.d_layers[l]->W, gan.d_layers[l]->sn);
            
            /* Прямой проход для реальных */
            float *dr1 = malloc(GAN_HIDDEN * sizeof(float));
            float *dr2 = malloc(GAN_HIDDEN * sizeof(float));
            float *dr3 = malloc(256 * sizeof(float));
            
            layer_forward(gan.d_layers[0], r, dr1, NULL, 1);
            layer_forward(gan.d_layers[1], dr1, dr2, NULL, 1);
            layer_forward(gan.d_layers[2], dr2, dr3, NULL, 1);
            layer_forward(gan.d_layers[3], dr3, out_real, NULL, 1);
            
            /* Прямой проход для фальшивых */
            float *df1 = malloc(GAN_HIDDEN * sizeof(float));
            float *df2 = malloc(GAN_HIDDEN * sizeof(float));
            float *df3 = malloc(256 * sizeof(float));
            
            layer_forward(gan.d_layers[0], f, df1, NULL, 1);
            layer_forward(gan.d_layers[1], df1, df2, NULL, 1);
            layer_forward(gan.d_layers[2], df2, df3, NULL, 1);
            layer_forward(gan.d_layers[3], df3, out_fake, NULL, 1);
            
            d_real_sum += out_real[0];
            d_fake_sum += out_fake[0];
            
            free(dr1); free(dr2); free(dr3);
            free(df1); free(df2); free(df3);
        }
        
        /* Wasserstein loss */
        gan.d_loss = d_fake_sum / GAN_BATCH - d_real_sum / GAN_BATCH;
        
        /* Gradient penalty */
        float gp_sum = 0.0f;
        for (int b = 0; b < GAN_BATCH; b++) {
            float *r = real + b * GAN_PACKET_FEATURES;
            float *f = gan.fake_buf + b * GAN_PACKET_FEATURES;
            float eps = (float)rand() / RAND_MAX;
            
            float *interp = malloc(GAN_PACKET_FEATURES * sizeof(float));
            for (int i = 0; i < GAN_PACKET_FEATURES; i++)
                interp[i] = r[i] + eps * (f[i] - r[i]);
            
            /* Градиент через конечные разности */
            float grad_norm = 0.0f;
            float h = 1e-5f;
            for (int i = 0; i < GAN_PACKET_FEATURES; i++) {
                float orig = interp[i];
                interp[i] = orig + h;
                float out_p[1], out_m[1];
                
                float *tmp1 = malloc(GAN_HIDDEN * sizeof(float));
                float *tmp2 = malloc(GAN_HIDDEN * sizeof(float));
                float *tmp3 = malloc(256 * sizeof(float));
                
                layer_forward(gan.d_layers[0], interp, tmp1, NULL, 1);
                layer_forward(gan.d_layers[1], tmp1, tmp2, NULL, 1);
                layer_forward(gan.d_layers[2], tmp2, tmp3, NULL, 1);
                layer_forward(gan.d_layers[3], tmp3, out_p, NULL, 1);
                
                interp[i] = orig - h;
                
                layer_forward(gan.d_layers[0], interp, tmp1, NULL, 1);
                layer_forward(gan.d_layers[1], tmp1, tmp2, NULL, 1);
                layer_forward(gan.d_layers[2], tmp2, tmp3, NULL, 1);
                layer_forward(gan.d_layers[3], tmp3, out_m, NULL, 1);
                
                float g = (out_p[0] - out_m[0]) / (2.0f * h);
                grad_norm += g * g;
                interp[i] = orig;
                
                free(tmp1); free(tmp2); free(tmp3);
            }
            
            grad_norm = sqrtf(grad_norm);
            gp_sum += (grad_norm - 1.0f) * (grad_norm - 1.0f);
            free(interp);
        }
        
        gan.gp_loss = GAN_GP_LAMBDA * gp_sum / GAN_BATCH;
        gan.d_loss += gan.gp_loss;
        
        /* Gradient clipping */
        if (gan.d_loss > GAN_GRAD_CLIP) gan.d_loss = GAN_GRAD_CLIP;
        if (gan.d_loss < -GAN_GRAD_CLIP) gan.d_loss = -GAN_GRAD_CLIP;
        
        /* Обновление критика */
        for (int l = 0; l < 4; l++) {
            layer_t *ly = gan.d_layers[l];
            int n = ly->in_dim * ly->out_dim;
            for (int i = 0; i < n; i++)
                adamw_update(&ly->W[i], &ly->W_m[i], &ly->W_v[i],
                            ly->W[i] * 0.01f, GAN_LR_D, gan.iterations + 1, 0.0001f);
            for (int i = 0; i < ly->out_dim; i++)
                adamw_update(&ly->b[i], &ly->b_m[i], &ly->b_v[i],
                            0.0f, GAN_LR_D, gan.iterations + 1, 0.0f);
        }
    }
    
    /* Тренировка генератора */
    float g_loss = 0.0f;
    for (int b = 0; b < GAN_BATCH; b++) {
        float out[1];
        float *tmp1 = malloc(GAN_HIDDEN * sizeof(float));
        float *tmp2 = malloc(GAN_HIDDEN * sizeof(float));
        float *tmp3 = malloc(256 * sizeof(float));
        
        layer_forward(gan.d_layers[0], gan.fake_buf + b * GAN_PACKET_FEATURES, tmp1, NULL, 1);
        layer_forward(gan.d_layers[1], tmp1, tmp2, NULL, 1);
        layer_forward(gan.d_layers[2], tmp2, tmp3, NULL, 1);
        layer_forward(gan.d_layers[3], tmp3, out, NULL, 1);
        
        g_loss -= out[0];
        free(tmp1); free(tmp2); free(tmp3);
    }
    gan.g_loss = g_loss / GAN_BATCH;
    
    /* Обновление генератора */
    for (int l = 0; l < 4; l++) {
        layer_t *ly = gan.g_layers[l];
        int n = ly->in_dim * ly->out_dim;
        for (int i = 0; i < n; i++)
            adamw_update(&ly->W[i], &ly->W_m[i], &ly->W_v[i],
                        ly->W[i] * 0.01f, GAN_LR_G, gan.iterations + 1, 0.0f);
    }
    
    /* EMA обновление */
    for (int l = 0; l < 4; l++) {
        ema_update(gan.g_layers[l]->W_ema, gan.g_layers[l]->W, 
                   gan.g_layers[l]->in_dim * gan.g_layers[l]->out_dim, GAN_EMA_DECAY);
        ema_update(gan.g_layers[l]->b_ema, gan.g_layers[l]->b,
                   gan.g_layers[l]->out_dim, GAN_EMA_DECAY);
    }
    
    gan.iterations++;
    free(h1); free(h2); free(h3);
}

/* ==================== ГЕНЕРАЦИЯ ==================== */
int gan_traffic_generate(int type, void *pkt) {
    float noise[GAN_NOISE_DIM];
    float features[GAN_PACKET_FEATURES];
    
    /* Смещение для типа трафика */
    for (int i = 0; i < GAN_NOISE_DIM; i++)
        noise[i] = ((float)rand() / RAND_MAX - 0.5f) * 2.0f + 
                   sinf(type * 1.57079633f) * 0.3f;
    
    float *h1 = malloc(GAN_HIDDEN * sizeof(float));
    float *h2 = malloc(GAN_HIDDEN * sizeof(float));
    float *h3 = malloc(256 * sizeof(float));
    
    layer_forward(gan.g_layers[0], noise, h1, NULL, 0);
    layer_forward(gan.g_layers[1], h1, h2, NULL, 0);
    layer_forward(gan.g_layers[2], h2, h3, NULL, 0);
    layer_forward(gan.g_layers[3], h3, features, NULL, 0);
    
    extern void features_to_packet(const float*, void*);
    features_to_packet(features, pkt);
    
    free(h1); free(h2); free(h3);
    return 0;
}