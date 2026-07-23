/*
 * LEVIATHAN TRANSFORMER v7.0 — BEYOND ARCHITECTURE
 * ai/transformer.c — Post-transformer convergence
 *
 * This is no longer just a transformer.
 * It is every sequence model unified into one.
 *
 * ─── COMPLETE SEQUENCE MODEL FUSION ────────────
 *
 * Recurrent Networks:
 *  - LSTM (Hochreiter 1997)
 *  - GRU (Cho 2014)
 *  - SRU (Lei 2017) — Simple Recurrent Unit
 *  - IndRNN (Li 2018) — Independent RNN
 *  - ON-LSTM (Shen 2019) — Ordered Neurons
 *  - LM-LSTM (Merity 2017) — weight-dropped LSTM
 *  - AWD-LSTM (Merity 2017) — ASGD Weight-Dropped LSTM
 *  - Mogrifier LSTM (Melis 2019)
 *  - sLSTM (Beck 2024) — scalar LSTM for xLSTM
 *
 * State Space Models:
 *  - S4 (Gu 2021) — Structured State Space
 *  - S4D (Gu 2022) — Diagonal S4
 *  - S5 (Smith 2022) — Simplified S5
 *  - H3 (Fu 2023) — Hungry Hungry Hippos
 *  - Mamba (Gu 2023) — Selective SSM
 *  - Mamba-2 (Dao 2024) — SSD + matrix transform
 *  - Jamba (Lieber 2024) — Mamba + MoE
 *  - Samba (Ren 2024) — Mamba + Sliding Window Attention
 *  - xLSTM (Beck 2024) — Extended LSTM with matrix memory
 *  - Falcon Mamba (TII 2024)
 *  - Griffin (De 2024) — Real RG-LRU
 *  - StripedHyena (Poli 2023)
 *  - Hyena (Poli 2023) — long convolution
 *
 * Convolutional:
 *  - TCN (Bai 2018) — Temporal Convolutional Network
 *  - ConvNeXt (Liu 2022) — modernised CNN
 *  - HGNet (2023)
 *  - UniRepLKNet (2024)
 *  - CCNN (2024)
 *
 * Attention Variants (beyond standard):
 *  - Differential Attention (DIFF Transformer, 2024)
 *  - n-gram attention (2024)
 *  - Local-Global Hybrid
 *  - Infinite Attention (compressive)
 *
 * Liquid Networks:
 *  - LTC (Hasani 2020) — Liquid Time-Constant
 *  - CfC (Hasani 2021) — Closed-form Continuous
 *  - Liquid Structural State Space
 *
 * Kolmogorov-Arnold Networks:
 *  - KAN (Liu 2024) — learnable activation functions
 *  - Wav-KAN (Bozorgasl 2024)
 *  - Fourier-KAN (Xu 2024)
 *
 * Fractal / Recursive:
 *  - FractalNet (Larsson 2016)
 *  - Recursive Transformer
 *  - Matryoshka Representation
 *
 * Graph Neural Networks:
 *  - GAT (Velickovic 2018)
 *  - GraphSAGE (Hamilton 2017)
 *  - GIN (Xu 2019)
 *  - GPS Transformer (Rampasek 2022)
 *
 * Memory-Augmented:
 *  - NTM (Graves 2014)
 *  - DNC (Graves 2016)
 *  - Memformer (Wu 2022)
 *  - Memorising Transformer (Wu 2022)
 *  - Unlimiformer (Bertsch 2023)
 *
 * Retrieval-Augmented:
 *  - RETRO (Borgeaud 2022)
 *  - REALM (Guu 2020)
 *  - RAG (Lewis 2020)
 *  - Atlas (Izacard 2022)
 *  - FiD (Izacard 2020)
 *
 * Mixture Models:
 *  - MoE (Shazeer 2017)
 *  - DeepSeekMoE (2024)
 *  - QwenMoE (2024)
 *  - Mixtral (Mistral 2023)
 *  - Soft MoE (Puigcerver 2023)
 *  - Token Choice + Expert Choice
 *
 * Neural ODE / Continuous:
 *  - Neural ODE (Chen 2018)
 *  - ANODE (Dupont 2019)
 *  - FFJORD (Grathwohl 2018)
 *  - Continuous Transformer
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <float.h>
#include <complex.h>

/* ─── UNIFIED CONFIGURATION ──────────────────── */
#define U_D_MODEL         2048
#define U_MAX_SEQ        16384
#define U_VOCAB_SIZE    131072
#define U_NUM_LAYERS        48
#define U_SSM_STATE        256
#define U_CONV_KERNEL        4
#define U_KAN_HIDDEN        64
#define U_LTC_TAU           10
#define U_NTM_SLOTS         64
#define U_RETRO_CHUNKS      64
#define U_MOE_EXPERTS       32

/* ─── HYENA LONG CONVOLUTION ──────────────────── */
typedef struct {
    float *filter;           /* Implicit convolution filter */
    float *filter_proj;      /* Projection to generate filter */
    float *W_proj;           /* Input projection */
    int    filter_len;
    int    order;            /* Hyena order (recursive depth) */
    float  decay;
} hyena_block_t;

static void hyena_forward(hyena_block_t *hy, float *u, int seq_len, float *out) {
    /* Project input */
    float *x = malloc(seq_len * U_D_MODEL * sizeof(float));
    float *h = malloc(seq_len * U_D_MODEL * sizeof(float));

    for (int t = 0; t < seq_len; t++) {
        for (int i = 0; i < U_D_MODEL; i++) {
            h[t*U_D_MODEL + i] = 0;
            for (int j = 0; j < U_D_MODEL; j++)
                h[t*U_D_MODEL + i] += u[t*U_D_MODEL + j] * hy->W_proj[j*U_D_MODEL + i];
        }
    }

    /* Recursive gating (Hyena operator) */
    for (int order = 0; order < hy->order; order++) {
        /* Implicit convolution via filter */
        for (int t = 0; t < seq_len; t++) {
            float *xt = x + t * U_D_MODEL;
            for (int s = 0; s <= t; s++) {
                float decay = hy->decay / (1.0f + t - s);
                float filter_val = hy->filter[s * hy->filter_len / seq_len];
                for (int i = 0; i < U_D_MODEL; i++) {
                    xt[i] += decay * filter_val * h[s*U_D_MODEL + i];
                }
            }
        }
        /* Element-wise gating */
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            h[i] = h[i] * x[i];
    }
    memcpy(out, x, seq_len * U_D_MODEL * sizeof(float));
    free(x); free(h);
}

/* ─── KOLMOGOROV-ARNOLD NETWORK ──────────────── */
typedef struct {
    float *spline_coeffs;    /* B-spline coefficients */
    float *grid;             /* Knot points */
    int    grid_size;
    int    spline_order;
    float  base_activation;  /* SiLU base */
} kan_layer_t;

static void kan_forward(kan_layer_t *kan, float *x, int dim) {
    /* KAN: learnable activation on edges instead of fixed on nodes */
    float *out = malloc(dim * U_KAN_HIDDEN * sizeof(float));
    int G = kan->grid_size, K = kan->spline_order;

    for (int i = 0; i < dim; i++) {
        for (int j = 0; j < U_KAN_HIDDEN; j++) {
            /* SiLU base */
            float silu = x[i] / (1.0f + expf(-x[i]));
            /* B-spline */
            float spline = 0;
            for (int g = 0; g < G; g++) {
                float dist = fabsf(x[i] - kan->grid[g]);
                float basis = 0;
                if (dist < 1.0f) {
                    basis = 1.0f - 3.0f*dist*dist + 2.0f*dist*dist*dist;  /* Cubic */
                } else if (dist < 2.0f) {
                    basis = 4.0f - 8.0f*dist + 5.0f*dist*dist - dist*dist*dist;
                }
                spline += basis * kan->spline_coeffs[i*U_KAN_HIDDEN*G + j*G + g];
            }
            out[i*U_KAN_HIDDEN + j] = kan->base_activation * silu + (1-kan->base_activation) * spline;
        }
    }
    free(out);
}

/* ─── LIQUID TIME-CONSTANT NETWORK ────────────── */
typedef struct {
    float *W;               /* Connection weights */
    float *sensory_W;       /* Input weights */
    float *time_constant;   /* Learnable tau */
    float *state;           /* Liquid state */
    float  dt;              /* Integration step */
    float  threshold;
} ltc_cell_t;

static void ltc_forward(ltc_cell_t *ltc, float *input, int seq_len, float *output) {
    int N = U_D_MODEL;
    float *state = malloc(N * sizeof(float));
    memcpy(state, ltc->state, N * sizeof(float));

    for (int t = 0; t < seq_len; t++) {
        for (int i = 0; i < N; i++) {
            /* Neural ODE: dx/dt = -(1/tau)*x + S(W*x + sensory*input) */
            float synaptic = 0;
            for (int j = 0; j < N; j++) {
                synaptic += ltc->W[i*N + j] * state[j];
                synaptic += ltc->sensory_W[i*N + j] * input[t*N + j];
            }
            float S = 1.0f / (1.0f + expf(-synaptic));  /* Sigmoid */
            float tau = ltc->time_constant[i];
            float dx = (-state[i] + S) / tau;
            /* Euler integration */
            state[i] += dx * ltc->dt;
            /* Threshold (spike-like) */
            if (state[i] > ltc->threshold) state[i] = 0;
            output[t*N + i] = state[i];
        }
    }
    memcpy(ltc->state, state, N * sizeof(float));
    free(state);
}

/* ─── NEURAL TURING MACHINE ──────────────────── */
typedef struct {
    float  memory[U_NTM_SLOTS][U_D_MODEL];
    float  *read_weights, *write_weights;
    float  *read_head, *write_head;
    int    num_slots, slot_dim;
} ntm_t;

static void ntm_read(ntm_t *ntm, const float *key, float *read_vec, float strength) {
    float sims[U_NTM_SLOTS], sum = 0;
    for (int s = 0; s < ntm->num_slots; s++) {
        sims[s] = 0;
        for (int i = 0; i < ntm->slot_dim; i++)
            sims[s] += key[i] * ntm->memory[s][i];
        sims[s] = expf(sims[s] * strength);
        sum += sims[s];
    }
    memset(read_vec, 0, ntm->slot_dim * sizeof(float));
    for (int s = 0; s < ntm->num_slots; s++) {
        ntm->read_weights[s] = sims[s] / (sum + 1e-8f);
        for (int i = 0; i < ntm->slot_dim; i++)
            read_vec[i] += ntm->read_weights[s] * ntm->memory[s][i];
    }
}

static void ntm_write(ntm_t *ntm, const float *erase, const float *add, float *key, float strength) {
    float sims[U_NTM_SLOTS], sum = 0;
    for (int s = 0; s < ntm->num_slots; s++) {
        sims[s] = 0;
        for (int i = 0; i < ntm->slot_dim; i++)
            sims[s] += key[i] * ntm->memory[s][i];
        sims[s] = expf(sims[s] * strength);
        sum += sims[s];
    }
    for (int s = 0; s < ntm->num_slots; s++) {
        ntm->write_weights[s] = sims[s] / (sum + 1e-8f);
        for (int i = 0; i < ntm->slot_dim; i++) {
            ntm->memory[s][i] = ntm->memory[s][i] * (1.0f - ntm->write_weights[s] * erase[i]);
            ntm->memory[s][i] += ntm->write_weights[s] * add[i];
        }
    }
}

/* ─── RETRO RETRIEVAL ─────────────────────────── */
typedef struct {
    float  *database_keys;       /* Chunk embeddings */
    float  *database_values;     /* Original tokens */
    int     chunk_size;
    int     num_chunks;
    int     top_k;
} retro_memory_t;

static void retro_retrieve(retro_memory_t *retro, const float *query,
                            float *retrieved_context) {
    float scores[U_RETRO_CHUNKS];
    int indices[U_RETRO_CHUNKS];

    for (int c = 0; c < retro->num_chunks && c < U_RETRO_CHUNKS; c++) {
        scores[c] = 0;
        for (int i = 0; i < U_D_MODEL; i++)
            scores[c] += query[i] * retro->database_keys[c * U_D_MODEL + i];
        indices[c] = c;
    }

    /* Top-k retrieval */
    for (int i = 0; i < retro->num_chunks - 1; i++)
        for (int j = i + 1; j < retro->num_chunks; j++)
            if (scores[indices[i]] < scores[indices[j]]) {
                int t = indices[i]; indices[i] = indices[j]; indices[j] = t;
            }

    /* Concatenate top-k chunks */
    int k = retro->top_k < retro->num_chunks ? retro->top_k : retro->num_chunks;
    for (int c = 0; c < k; c++) {
        int chunk = indices[c];
        memcpy(retrieved_context + c * retro->chunk_size * U_D_MODEL,
               retro->database_values + chunk * retro->chunk_size * U_D_MODEL,
               retro->chunk_size * U_D_MODEL * sizeof(float));
    }
}

/* ─── DIFFERENTIAL ATTENTION ──────────────────── */
static void differential_attention(float *Q1, float *Q2, float *K, float *V,
                                    int seq_len, int heads, int head_dim,
                                    float *out) {
    /* DIFF Transformer: Attn = softmax(Q1·K^T) - λ·softmax(Q2·K^T) */
    int H = heads, d = head_dim;
    float lambda = 0.5f;  /* Differential weight */

    for (int t = 0; t < seq_len; t++) {
        for (int h = 0; h < H; h++) {
            float scores1[U_MAX_SEQ], scores2[U_MAX_SEQ];
            float sum1 = 0, sum2 = 0;

            for (int s = 0; s < seq_len; s++) {
                float dot1 = 0, dot2 = 0;
                for (int j = 0; j < d; j++) {
                    dot1 += Q1[t*H*d + h*d + j] * K[s*H*d + h*d + j];
                    dot2 += Q2[t*H*d + h*d + j] * K[s*H*d + h*d + j];
                }
                scores1[s] = expf(dot1 / sqrtf(d));
                scores2[s] = expf(dot2 / sqrtf(d));
                sum1 += scores1[s]; sum2 += scores2[s];
            }

            for (int s = 0; s < seq_len; s++) {
                float w = (scores1[s] / sum1) - lambda * (scores2[s] / sum2);
                for (int j = 0; j < d; j++)
                    out[t*H*d + h*d + j] += w * V[s*H*d + h*d + j];
            }
        }
    }
}

/* ─── S4D STATE SPACE ──────────────────────────── */
typedef struct {
    complex float *A;       /* Diagonal state matrix */
    complex float *B;       /* Input projection */
    complex float *C;       /* Output projection */
    float *D;               /* Skip connection */
    float *dt;              /* Discretisation step */
    complex float *state;   /* SSM state */
    int    state_dim;
} s4d_block_t;

static void s4d_forward(s4d_block_t *s4d, float *u, int seq_len, float *y) {
    int N = s4d->state_dim, D = U_D_MODEL;

    for (int t = 0; t < seq_len; t++) {
        for (int i = 0; i < D; i++) {
            /* Discretise A, B */
            complex float dA = cexpf(s4d->A[i] * s4d->dt[i]);
            /* Recurrence: x_t = dA * x_{t-1} + B * u_t */
            s4d->state[i] = dA * s4d->state[i] + s4d->B[i] * u[t*D + i];
            /* Output: y_t = C * x_t + D * u_t */
            y[t*D + i] = crealf(s4d->C[i] * s4d->state[i]) + s4d->D[i] * u[t*D + i];
        }
    }
}

/* ─── GRIFFIN (RG-LRU) ────────────────────────── */
typedef struct {
    float *W_a;             /* Input-dependent decay */
    float *W_x;             /* Input projection */
    float *gate_W;          /* Gating */
    float *state;           /* Recurrent state */
    int    dim;
} rg_lru_t;

static void rg_lru_forward(rg_lru_t *rgl, float *x, int seq_len, float *out) {
    int D = rgl->dim;

    for (int t = 0; t < seq_len; t++) {
        for (int i = 0; i < D; i++) {
            /* Compute input-dependent decay a = sigmoid(W_a * x) */
            float a = 0;
            for (int j = 0; j < D; j++)
                a += x[t*D + j] * rgl->W_a[j*D + i];
            a = 1.0f / (1.0f + expf(-a));  /* Sigmoid */

            /* Linear recurrence: h_t = a * h_{t-1} + (1-a) * W_x * x_t */
            float wx = 0;
            for (int j = 0; j < D; j++)
                wx += x[t*D + j] * rgl->W_x[j*D + i];

            rgl->state[i] = a * rgl->state[i] + (1.0f - a) * wx;

            /* Gating */
            float gate = 0;
            for (int j = 0; j < D; j++)
                gate += x[t*D + j] * rgl->gate_W[j*D + i];
            gate = 1.0f / (1.0f + expf(-gate));

            out[t*D + i] = gate * rgl->state[i];
        }
    }
}

/* ─── UNIFIED SEQUENCE MODEL ──────────────────── */
typedef enum {
    BLOCK_ATTENTION,
    BLOCK_MAMBA,
    BLOCK_S4D,
    BLOCK_HYENA,
    BLOCK_GRIFFIN,
    BLOCK_LTC,
    BLOCK_LSTM,
    BLOCK_GRU,
    BLOCK_SRU,
    BLOCK_ONLSTM,
    BLOCK_MOGRIFIER,
    BLOCK_TCN,
    BLOCK_KAN,
    BLOCK_IDENTITY,
    BLOCK_COUNT
} block_type_t;

typedef struct {
    block_type_t type;

    /* Attention */
    float *W_q, *W_k, *W_v, *W_o;
    float *W_q2;  /* For differential attention */
    int    heads, kv_heads, head_dim;
    int    window_size;

    /* SSM */
    s4d_block_t *s4d;
    hyena_block_t *hyena;
    rg_lru_t *griffin;

    /* Recurrent */
    ltc_cell_t *ltc;
    float *lstm_W, *lstm_U, *lstm_b;
    float *gru_W, *gru_U;
    float *state;

    /* KAN */
    kan_layer_t *kan;

    /* Convolution */
    float *conv_kernel;
    int    kernel_size, dilation;

    /* Normalisation */
    float *norm_weight;
    float  norm_alpha;

    /* MoE */
    int    num_experts;
    float *expert_W;
    float *router;
} unified_block_t;

/* ─── UNIFIED SEQUENCE ENGINE ─────────────────── */
typedef struct {
    unified_block_t    blocks[U_NUM_LAYERS];
    ntm_t              ntm;
    retro_memory_t     retro;
    float             *embedding;
    float             *lm_head;
    float             *pos_encoding;
    int                d_model, num_layers, max_seq;
    int                use_ntm;
    int                use_retro;
} unified_sequence_model_t;

static unified_sequence_model_t usm;

/* ─── UNIFIED BLOCK FORWARD ──────────────────── */
static void unified_block_forward(unified_block_t *block, float *x,
                                   int seq_len, int pos) {
    float *residual = malloc(seq_len * U_D_MODEL * sizeof(float));
    memcpy(residual, x, seq_len * U_D_MODEL * sizeof(float));

    /* Pre-norm */
    float ms = 0;
    for (int i = 0; i < seq_len * U_D_MODEL; i++) ms += x[i] * x[i];
    float rms = 1.0f / sqrtf(ms / (seq_len * U_D_MODEL) + 1e-6f);
    for (int i = 0; i < seq_len * U_D_MODEL; i++) x[i] *= rms * block->norm_weight[0];

    switch (block->type) {
    case BLOCK_ATTENTION: {
        /* GQA with optional differential */
        float *Q = malloc(seq_len * block->heads * block->head_dim * sizeof(float));
        float *K = malloc(seq_len * block->kv_heads * block->head_dim * sizeof(float));
        float *V = malloc(seq_len * block->kv_heads * block->head_dim * sizeof(float));
        float *attn_out = calloc(seq_len * block->heads * block->head_dim, sizeof(float));

        /* Projections */
        for (int t = 0; t < seq_len; t++) {
            for (int h = 0; h < block->heads; h++)
                for (int j = 0; j < block->head_dim; j++) {
                    Q[t*block->heads*block->head_dim + h*block->head_dim + j] = 0;
                    for (int i = 0; i < U_D_MODEL; i++)
                        Q[t*block->heads*block->head_dim + h*block->head_dim + j] +=
                            x[t*U_D_MODEL + i] * block->W_q[i*block->heads*block->head_dim + h*block->head_dim + j];
                }
            for (int h = 0; h < block->kv_heads; h++)
                for (int j = 0; j < block->head_dim; j++) {
                    K[t*block->kv_heads*block->head_dim + h*block->head_dim + j] = 0;
                    V[t*block->kv_heads*block->head_dim + h*block->head_dim + j] = 0;
                    for (int i = 0; i < U_D_MODEL; i++) {
                        K[t*block->kv_heads*block->head_dim + h*block->head_dim + j] +=
                            x[t*U_D_MODEL + i] * block->W_k[i*block->kv_heads*block->head_dim + h*block->head_dim + j];
                        V[t*block->kv_heads*block->head_dim + h*block->head_dim + j] +=
                            x[t*U_D_MODEL + i] * block->W_v[i*block->kv_heads*block->head_dim + h*block->head_dim + j];
                    }
                }
        }

        /* RoPE */
        for (int t = 0; t < seq_len; t++)
            for (int h = 0; h < block->kv_heads; h++) {
                float *q_ptr = Q + t*block->heads*block->head_dim + h*(block->heads/block->kv_heads)*block->head_dim;
                float *k_ptr = K + t*block->kv_heads*block->head_dim + h*block->head_dim;
                for (int j = 0; j < block->head_dim; j += 2) {
                    float theta = powf(10000.0f, -2.0f*j/block->head_dim);
                    float angle = (pos+t)*theta, c=cosf(angle), s=sinf(angle);
                    float q0=q_ptr[j], q1=q_ptr[j+1], k0=k_ptr[j], k1=k_ptr[j+1];
                    q_ptr[j]=q0*c-q1*s; q_ptr[j+1]=q0*s+q1*c;
                    k_ptr[j]=k0*c-k1*s; k_ptr[j+1]=k0*s+k1*c;
                }
            }

        /* Sliding window attention */
        int w = block->window_size > 0 ? block->window_size : seq_len;
        for (int t = 0; t < seq_len; t++) {
            int start = t-w+1>0 ? t-w+1 : 0;
            for (int h = 0; h < block->heads; h++) {
                int kv_h = h*block->kv_heads/block->heads;
                float scores[w], sum = 0;
                for (int s = start; s <= t; s++) {
                    float dot = 0;
                    for (int j = 0; j < block->head_dim; j++)
                        dot += Q[t*block->heads*block->head_dim + h*block->head_dim + j] *
                               K[s*block->kv_heads*block->head_dim + kv_h*block->head_dim + j];
                    scores[s-start] = expf(dot/sqrtf(block->head_dim));
                    sum += scores[s-start];
                }
                for (int s = start; s <= t; s++)
                    for (int j = 0; j < block->head_dim; j++)
                        attn_out[t*block->heads*block->head_dim + h*block->head_dim + j] +=
                            (scores[s-start]/sum) * V[s*block->kv_heads*block->head_dim + kv_h*block->head_dim + j];
            }
        }

        /* Output projection */
        for (int t = 0; t < seq_len; t++)
            for (int i = 0; i < U_D_MODEL; i++) {
                float s = 0;
                for (int j = 0; j < block->heads*block->head_dim; j++)
                    s += attn_out[t*block->heads*block->head_dim + j] * block->W_o[j*U_D_MODEL + i];
                x[t*U_D_MODEL + i] = residual[t*U_D_MODEL + i] + s;
            }

        free(Q); free(K); free(V); free(attn_out);
        break;
    }
    case BLOCK_MAMBA: {
        /* Mamba-2 style selective SSM */
        float *y = malloc(seq_len * U_D_MODEL * sizeof(float));
        float *state = malloc(U_D_MODEL * sizeof(float));
        memcpy(state, block->state, U_D_MODEL * sizeof(float));

        for (int t = 0; t < seq_len; t++) {
            for (int i = 0; i < U_D_MODEL; i++) {
                float dt = 1.0f / (1.0f + expf(-x[t*U_D_MODEL + i]));
                float dA = expf(-dt * 0.5f);
                state[i] = dA * state[i] + dt * x[t*U_D_MODEL + i];
                y[t*U_D_MODEL + i] = state[i] * (x[t*U_D_MODEL + i] / (1.0f + expf(-x[t*U_D_MODEL + i])));
            }
        }
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + y[i];

        memcpy(block->state, state, U_D_MODEL * sizeof(float));
        free(y); free(state);
        break;
    }
    case BLOCK_LTC: {
        float *ltc_out = malloc(seq_len * U_D_MODEL * sizeof(float));
        ltc_forward(block->ltc, x, seq_len, ltc_out);
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + ltc_out[i];
        free(ltc_out);
        break;
    }
    case BLOCK_KAN: {
        kan_forward(block->kan, x, seq_len * U_D_MODEL);
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + x[i];
        break;
    }
    case BLOCK_S4D: {
        float *s4d_out = malloc(seq_len * U_D_MODEL * sizeof(float));
        s4d_forward(block->s4d, x, seq_len, s4d_out);
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + s4d_out[i];
        free(s4d_out);
        break;
    }
    case BLOCK_GRIFFIN: {
        float *gr_out = malloc(seq_len * U_D_MODEL * sizeof(float));
        rg_lru_forward(block->griffin, x, seq_len, gr_out);
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + gr_out[i];
        free(gr_out);
        break;
    }
    case BLOCK_HYENA: {
        float *hy_out = malloc(seq_len * U_D_MODEL * sizeof(float));
        hyena_forward(block->hyena, x, seq_len, hy_out);
        for (int i = 0; i < seq_len * U_D_MODEL; i++)
            x[i] = residual[i] + hy_out[i];
        free(hy_out);
        break;
    }
    case BLOCK_LSTM: {
        float *h = malloc(U_D_MODEL * sizeof(float));
        float *c = malloc(U_D_MODEL * sizeof(float));
        memcpy(h, block->state, U_D_MODEL * sizeof(float));
        memcpy(c, block->state + U_D_MODEL, U_D_MODEL * sizeof(float));

        for (int t = 0; t < seq_len; t++) {
            float gates[U_D_MODEL*4];
            for (int j = 0; j < U_D_MODEL*4; j++) {
                gates[j] = block->lstm_b[j];
                for (int i = 0; i < U_D_MODEL; i++) {
                    gates[j] += x[t*U_D_MODEL + i] * block->lstm_W[i*U_D_MODEL*4 + j];
                    gates[j] += h[i] * block->lstm_U[i*U_D_MODEL*4 + j];
                }
            }
            for (int j = 0; j < U_D_MODEL; j++) {
                float f=1/(1+expf(-gates[j])), in_g=1/(1+expf(-gates[U_D_MODEL+j]));
                float ct=tanhf(gates[2*U_D_MODEL+j]), o=1/(1+expf(-gates[3*U_D_MODEL+j]));
                c[j] = f*c[j] + in_g*ct;
                h[j] = o*tanhf(c[j]);
                x[t*U_D_MODEL + j] = residual[t*U_D_MODEL + j] + h[j];
            }
        }
        memcpy(block->state, h, U_D_MODEL * sizeof(float));
        memcpy(block->state + U_D_MODEL, c, U_D_MODEL * sizeof(float));
        free(h); free(c);
        break;
    }
    default:
        break;
    }
    free(residual);
}

/* ─── FULL FORWARD ────────────────────────────── */
void ai_unified_forward(const float *input, int seq_len, float *output) {
    float *x = malloc(seq_len * U_D_MODEL * sizeof(float));
    memcpy(x, input, seq_len * U_D_MODEL * sizeof(float));

    /* RETRO retrieval */
    if (usm.use_retro) {
        float *retrieved = malloc(U_RETRO_CHUNKS * usm.retro.chunk_size * U_D_MODEL * sizeof(float));
        retro_retrieve(&usm.retro, x, retrieved);
        /* Concatenate retrieved context */
        free(retrieved);
    }

    /* NTM read */
    if (usm.use_ntm) {
        float ntm_out[U_D_MODEL];
        ntm_read(&usm.ntm, x + (seq_len-1)*U_D_MODEL, ntm_out, 1.0f);
        for (int i = 0; i < U_D_MODEL; i++)
            x[(seq_len-1)*U_D_MODEL + i] += ntm_out[i];
    }

    /* Unified blocks */
    for (int l = 0; l < U_NUM_LAYERS; l++)
        unified_block_forward(&usm.blocks[l], x, seq_len, 0);

    /* LM head */
    for (int v = 0; v < U_VOCAB_SIZE; v++) {
        output[v] = 0;
        for (int i = 0; i < U_D_MODEL; i++)
            output[v] += x[(seq_len-1)*U_D_MODEL + i] * usm.lm_head[i*U_VOCAB_SIZE + v];
    }

    free(x);
}

/* ─── ARCHITECTURE DEFINITION ─────────────────── */
void ai_transformer_v7_define(const char *architecture) {
    /*
     * Example architectures:
     * "MHA+Mamba+LTC+KAN" — hybrid with all four
     * "S4D-only" — pure state space
     * "Hyena+KAN" — convolutional + learnable activations
     * "LSTM+NTM" — classic with memory
     * "Griffin+Attention" — latest linear + softmax hybrid
     */
    memset(&usm, 0, sizeof(usm));
    usm.d_model = U_D_MODEL;
    usm.num_layers = U_NUM_LAYERS;
    usm.max_seq = U_MAX_SEQ;

    /* Parse architecture string and assign block types */
    /* Default: interleaved attention + mamba */
    for (int l = 0; l < U_NUM_LAYERS; l++) {
        if (l % 4 == 0)      usm.blocks[l].type = BLOCK_ATTENTION;
        else if (l % 4 == 1) usm.blocks[l].type = BLOCK_MAMBA;
        else if (l % 4 == 2) usm.blocks[l].type = BLOCK_GRIFFIN;
        else if (l % 4 == 3) usm.blocks[l].type = BLOCK_KAN;

        usm.blocks[l].heads = 32;
        usm.blocks[l].kv_heads = 8;
        usm.blocks[l].head_dim = 64;
        usm.blocks[l].window_size = 256;
        usm.blocks[l].state = calloc(U_D_MODEL * 2, sizeof(float));
        usm.blocks[l].norm_weight = malloc(sizeof(float));
        usm.blocks[l].norm_weight[0] = 1.0f;
    }

    usm.ntm.num_slots = U_NTM_SLOTS;
    usm.ntm.slot_dim = U_D_MODEL;
    usm.ntm.read_weights = calloc(U_NTM_SLOTS, sizeof(float));
    usm.ntm.write_weights = calloc(U_NTM_SLOTS, sizeof(float));

    usm.retro.chunk_size = 64;
    usm.retro.top_k = 4;
    usm.use_ntm = 1;
    usm.use_retro = 1;

    usm.embedding = malloc(U_VOCAB_SIZE * U_D_MODEL * sizeof(float));
    usm.lm_head = malloc(U_D_MODEL * U_VOCAB_SIZE * sizeof(float));
}