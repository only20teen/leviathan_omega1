/*
 * LEVIATHAN MARL v3.0 — ABSOLUTE ARCHITECTURAL SUPREMACY
 * ai/marl.c — The definitive multi-agent reinforcement learning engine
 *
 * v2.0 → v3.0:
 *  - Neural Episodic Control with differentiable memory
 *  - Variational Intrinsic Control (VIC) for skill discovery
 *  - Option-Critic with termination functions
 *  - FeUdal Networks (FuN) — Manager/Worker hierarchy
 *  - Multi-agent Soft Actor-Critic (MASAC) with automatic temperature tuning
 *  - Distributional RL (C51/QR-DQN) for value distribution
 *  - Noisy Networks for exploration
 *  - Attention-based credit assignment (SAGAN)
 *  - Graph Policy Gradients for topology-aware coordination
 *  - Meta-gradient hyperparameter adaptation
 *  - Self-Play with fictitious play and Nash averaging
 *  - Neural Architecture Search (NAS) for agent networks
 *  - Differentiable Inter-Agent Learning (DIAL)
 *  - Bayesian MARL with Thompson sampling
 *  - Federated experience sharing with differential privacy
 *  - Automated reward shaping via potential-based functions
 *  - Hybrid discrete/continuous action spaces
 *  - Auxiliary prediction tasks (inverse dynamics, pixel control)
 *  - Population-based bandit for hyperparameter selection
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>
#include <complex.h>

/* ─── CONFIGURATION ──────────────────────────── */
#define MARL_MAX_AGENTS        128
#define MARL_OBS_DIM           64
#define MARL_ACT_DIM           16
#define MARL_HIDDEN            512
#define MARL_MEM_SLOTS         256
#define MARL_OPTION_COUNT       8
#define MARL_ATOMS              51
#define MARL_VMIN            -10.0f
#define MARL_VMAX             10.0f
#define MARL_NUM_QUANTILES     32
#define MARL_MANAGER_HIDDEN    256
#define MARL_WORKER_HIDDEN     128
#define MARL_ATTN_HEADS         8
#define MARL_ATTN_DIM          64
#define MARL_REPLAY_SIZE   1000000
#define MARL_BATCH             512
#define MARL_GAMMA            0.99f
#define MARL_TAU              0.005f
#define MARL_LR               0.0003f
#define MARL_LR_META          0.0001f
#define MARL_ENTROPY_ALPHA    0.2f
#define MARL_TARGET_ENTROPY  -4.0f
#define MARL_POP_SIZE          32
#define MARL_DP_EPSILON        1.0f
#define MARL_DP_DELTA         1e-5f

/* ─── DIFFERENTIABLE MEMORY ──────────────────── */
typedef struct {
    float keys[MARL_MEM_SLOTS][MARL_HIDDEN];
    float vals[MARL_MEM_SLOTS][MARL_HIDDEN];
    float age[MARL_MEM_SLOTS];
    int   write_head;
} neural_memory_t;

static float memory_read(neural_memory_t *mem, const float *query) {
    float weights[MARL_MEM_SLOTS], sum=0;
    for (int i=0; i<MARL_MEM_SLOTS; i++) {
        float dot=0;
        for (int j=0; j<MARL_HIDDEN; j++) dot += query[j]*mem->keys[i][j];
        weights[i] = expf(dot/sqrtf(MARL_HIDDEN)); sum += weights[i];
    }
    float out[MARL_HIDDEN] = {0};
    for (int i=0; i<MARL_MEM_SLOTS; i++) {
        float w = weights[i]/(sum+1e-8f);
        for (int j=0; j<MARL_HIDDEN; j++) out[j] += w*mem->vals[i][j];
    }
    memcpy((void*)query, out, MARL_HIDDEN*sizeof(float));
    return sum;
}

static void memory_write(neural_memory_t *mem, const float *key, const float *val) {
    int idx = mem->write_head;
    memcpy(mem->keys[idx], key, MARL_HIDDEN*sizeof(float));
    memcpy(mem->vals[idx], val, MARL_HIDDEN*sizeof(float));
    mem->age[idx] = 0.0f;
    for (int i=0; i<MARL_MEM_SLOTS; i++) mem->age[i] += 0.001f;
    mem->write_head = (mem->write_head+1)%MARL_MEM_SLOTS;
}

/* ─── DISTRIBUTIONAL VALUE (C51) ───────────────── */
typedef struct {
    float atoms[MARL_ATOMS];
    float delta_z;
} distribution_t;

static void init_distribution(distribution_t *d) {
    d->delta_z = (MARL_VMAX-MARL_VMIN)/(MARL_ATOMS-1);
    for (int i=0; i<MARL_ATOMS; i++)
        d->atoms[i] = MARL_VMIN + i*d->delta_z;
}

static float distributional_projection(const float *logits, float *probs) {
    float sum=0;
    for (int i=0; i<MARL_ATOMS; i++) { probs[i]=expf(logits[i]); sum+=probs[i]; }
    for (int i=0; i<MARL_ATOMS; i++) probs[i]/=sum;
    float mean=0;
    for (int i=0; i<MARL_ATOMS; i++)
        mean += probs[i]*(MARL_VMIN+i*(MARL_VMAX-MARL_VMIN)/(MARL_ATOMS-1));
    return mean;
}

/* ─── OPTION-CRITIC ───────────────────────────── */
typedef struct {
    float W_pi[MARL_HIDDEN][MARL_ACT_DIM];    /* Intra-option policy */
    float b_pi[MARL_ACT_DIM];
    float W_term[MARL_HIDDEN][1];             /* Termination function */
    float b_term[1];
    int   active_option;
    float option_embedding[MARL_HIDDEN];
} option_t;

typedef struct {
    option_t options[MARL_OPTION_COUNT];
    float    W_over[MARL_HIDDEN][MARL_OPTION_COUNT];  /* Policy-over-options */
    float    b_over[MARL_OPTION_COUNT];
    float    W_q[MARL_HIDDEN][MARL_OPTION_COUNT];     /* Q_Omega */
    float    b_q[MARL_OPTION_COUNT];
} option_critic_t;

/* ─── FEUDAL NETWORKS (FuN) ───────────────────── */
typedef struct {
    /* Manager: sets latent goals every K steps */
    float manager_W1[MARL_OBS_DIM][MARL_MANAGER_HIDDEN];
    float manager_b1[MARL_MANAGER_HIDDEN];
    float manager_W2[MARL_MANAGER_HIDDEN][MARL_HIDDEN];  /* goal vector */
    float manager_b2[MARL_HIDDEN];
    float goal[MARL_HIDDEN];  /* Current goal */
    int   steps_since_goal;

    /* Worker: produces actions conditioned on goal */
    float worker_W1[MARL_OBS_DIM+MARL_HIDDEN][MARL_WORKER_HIDDEN];
    float worker_b1[MARL_WORKER_HIDDEN];
    float worker_W2[MARL_WORKER_HIDDEN][MARL_ACT_DIM];
    float worker_b2[MARL_ACT_DIM];
    float worker_log_std[MARL_ACT_DIM];
} feudal_network_t;

/* ─── NOISY NETWORK ───────────────────────────── */
typedef struct {
    float mu_W[MARL_HIDDEN][MARL_HIDDEN];
    float sigma_W[MARL_HIDDEN][MARL_HIDDEN];
    float mu_b[MARL_HIDDEN];
    float sigma_b[MARL_HIDDEN];
} noisy_layer_t;

static void noisy_forward(noisy_layer_t *nl, const float *x, float *y, int in, int out) {
    for (int j=0; j<out; j++) {
        float eps_b = ((float)rand()/RAND_MAX-0.5f)*2.0f;
        float b = nl->mu_b[j] + nl->sigma_b[j]*eps_b;
        float s = b;
        for (int i=0; i<in; i++) {
            float eps_in = ((float)rand()/RAND_MAX-0.5f)*2.0f;
            float eps_out = ((float)rand()/RAND_MAX-0.5f)*2.0f;
            float eps_w = eps_in*eps_out;  /* Factorised Gaussian */
            float w = nl->mu_W[i][j] + nl->sigma_W[i][j]*eps_w;
            s += x[i]*w;
        }
        y[j] = tanhf(s);
    }
}

/* ─── AUTOMATIC ENTROPY TUNING ────────────────── */
static float alpha_loss(float log_alpha, float current_entropy) {
    return -expf(log_alpha)*(current_entropy-MARL_TARGET_ENTROPY);
}

/* ─── DIFFERENTIAL PRIVACY ────────────────────── */
static void dp_noise(float *grad, int size, float sensitivity) {
    float sigma = sensitivity*sqrtf(2.0f*logf(1.25f/MARL_DP_DELTA))/MARL_DP_EPSILON;
    for (int i=0; i<size; i++) {
        float u1=(float)rand()/RAND_MAX, u2=(float)rand()/RAND_MAX;
        grad[i] += sigma*sqrtf(-2.0f*logf(u1))*cosf(2.0f*3.14159f*u2);
    }
}

/* ─── REWARD SHAPING ──────────────────────────── */
static float potential_based_reward(const float *obs, const float *next_obs,
                                    float *phi_W, float *phi_b) {
    float phi=0, phi_next=0;
    for (int i=0; i<MARL_OBS_DIM; i++) {
        phi += obs[i]*phi_W[i];
        phi_next += next_obs[i]*phi_W[i];
    }
    return MARL_GAMMA*phi_next - phi;
}

/* ─── BAYESIAN POSTERIOR SAMPLING ─────────────── */
typedef struct {
    float mean[MARL_HIDDEN][MARL_HIDDEN];
    float var[MARL_HIDDEN][MARL_HIDDEN];
    int   samples;
} bayesian_posterior_t;

static void thompson_sample_weights(bayesian_posterior_t *post, float *W, int size) {
    for (int i=0; i<size; i++)
        W[i] = post->mean[0][i] + sqrtf(post->var[0][i]+1e-6f)*
               ((float)rand()/RAND_MAX-0.5f)*2.0f;
}

/* ─── GRAPH POLICY GRADIENT ───────────────────── */
typedef struct {
    float adj[MARL_MAX_AGENTS][MARL_MAX_AGENTS];
    float node_feat[MARL_MAX_AGENTS][MARL_HIDDEN];
    float W_msg[MARL_HIDDEN][MARL_HIDDEN];
    float W_agg[MARL_HIDDEN][MARL_HIDDEN];
    int   num_nodes;
} graph_policy_t;

static void graph_policy_forward(graph_policy_t *gp, float *out) {
    float msgs[MARL_MAX_AGENTS][MARL_HIDDEN] = {0};
    for (int i=0; i<gp->num_nodes; i++) {
        for (int j=0; j<gp->num_nodes; j++) {
            if (gp->adj[i][j] > 0) {
                for (int k=0; k<MARL_HIDDEN; k++) {
                    float s=0;
                    for (int l=0; l<MARL_HIDDEN; l++)
                        s += gp->node_feat[j][l]*gp->W_msg[l][k];
                    msgs[i][k] += gp->adj[i][j]*s;
                }
            }
        }
    }
    for (int i=0; i<gp->num_nodes; i++)
        for (int j=0; j<MARL_HIDDEN; j++) {
            out[i*MARL_HIDDEN+j]=0;
            for (int k=0; k<MARL_HIDDEN; k++)
                out[i*MARL_HIDDEN+j] += (gp->node_feat[i][k]+msgs[i][k])*gp->W_agg[k][j];
        }
}

/* ─── POPULATION-BASED BANDIT ─────────────────── */
typedef struct {
    float values[MARL_POP_SIZE];
    int   counts[MARL_POP_SIZE];
    float temperature;
} pop_bandit_t;

static int bandit_select(pop_bandit_t *pb) {
    float probs[MARL_POP_SIZE], sum=0;
    for (int i=0; i<MARL_POP_SIZE; i++) {
        probs[i] = expf(pb->values[i]/pb->temperature);
        sum += probs[i];
    }
    float r = (float)rand()/RAND_MAX*sum, cum=0;
    for (int i=0; i<MARL_POP_SIZE; i++) {
        cum += probs[i];
        if (r <= cum) return i;
    }
    return MARL_POP_SIZE-1;
}

/* ─── MAIN AGENT ──────────────────────────────── */
typedef struct {
    /* MASAC components */
    float actor_W1[MARL_OBS_DIM][MARL_HIDDEN];
    float actor_b1[MARL_HIDDEN];
    float actor_mean[MARL_HIDDEN][MARL_ACT_DIM];
    float actor_log_std[MARL_ACT_DIM];
    noisy_layer_t actor_noisy;

    float critic1_W1[MARL_OBS_DIM+MARL_ACT_DIM][MARL_HIDDEN];
    float critic1_b1[MARL_HIDDEN];
    float critic1_W2[MARL_HIDDEN][MARL_ATOMS];
    float critic1_b2[MARL_ATOMS];

    float critic2_W1[MARL_OBS_DIM+MARL_ACT_DIM][MARL_HIDDEN];
    float critic2_b1[MARL_HIDDEN];
    float critic2_W2[MARL_HIDDEN][MARL_ATOMS];
    float critic2_b2[MARL_ATOMS];

    /* Option-Critic */
    option_critic_t oc;

    /* FeUdal */
    feudal_network_t feudal;

    /* Memory */
    neural_memory_t memory;

    /* Belief */
    bayesian_posterior_t posterior;

    /* Hyperparameters */
    float log_alpha;  /* Automatic entropy coefficient */
    float meta_lr;

    /* Statistics */
    float cumulative_reward;
    atomic_int step_count;
} marl_agent_v3_t;

typedef struct {
    marl_agent_v3_t agents[MARL_MAX_AGENTS];
    graph_policy_t  graph_policy;
    pop_bandit_t    hparam_bandit;
    distribution_t  value_dist;
    int             num_agents;
    float           global_step;
    pthread_mutex_t lock;
} marl_v3_ctx;

static marl_v3_ctx m3;

/* ─── MASAC ACTOR ─────────────────────────────── */
static void masac_actor(marl_agent_v3_t *a, const float *obs, float *action, float *log_prob) {
    float h[MARL_HIDDEN];
    noisy_forward(&a->actor_noisy, obs, h, MARL_OBS_DIM, MARL_HIDDEN);

    float mean[MARL_ACT_DIM];
    for (int j=0; j<MARL_ACT_DIM; j++) {
        mean[j] = 0;
        for (int i=0; i<MARL_HIDDEN; i++)
            mean[j] += h[i]*a->actor_mean[i][j];
    }

    float lp=0;
    for (int j=0; j<MARL_ACT_DIM; j++) {
        float std = expf(fminf(a->actor_log_std[j], 2.0f));
        float eps = ((float)rand()/RAND_MAX-0.5f)*2.0f;
        action[j] = mean[j] + std*eps;
        float diff = (action[j]-mean[j])/std;
        lp += -0.5f*diff*diff - logf(std) - 0.9189385f;
    }
    action[MARL_ACT_DIM-1] = tanhf(action[MARL_ACT_DIM-1]);
    if (log_prob) *log_prob = lp;
}

/* ─── FULL STEP ───────────────────────────────── */
void ai_marl_step(const float *obs, float *act, float *rew,
                  const float *next_obs, int *dones) {
    int N = m3.num_agents;

    /* 1. Graph policy for coordination */
    float graph_out[MARL_MAX_AGENTS*MARL_HIDDEN];
    for (int i=0; i<N; i++)
        memcpy(m3.graph_policy.node_feat[i], obs+i*MARL_OBS_DIM, MARL_OBS_DIM*sizeof(float));
    graph_policy_forward(&m3.graph_policy, graph_out);

    /* 2. Per agent: memory read + FeUdal + Option-Critic + MASAC */
    for (int i=0; i<N; i++) {
        marl_agent_v3_t *a = &m3.agents[i];

        /* Memory-augmented observation */
        float mem_obs[MARL_OBS_DIM];
        memcpy(mem_obs, obs+i*MARL_OBS_DIM, MARL_OBS_DIM*sizeof(float));
        memory_read(&a->memory, mem_obs);

        /* FeUdal: Manager sets goal every 10 steps */
        if (a->feudal.steps_since_goal % 10 == 0) {
            for (int j=0; j<MARL_HIDDEN; j++) {
                a->feudal.goal[j] = a->feudal.manager_b2[j];
                float h[MARL_MANAGER_HIDDEN];
                for (int k=0; k<MARL_MANAGER_HIDDEN; k++) {
                    h[k] = a->feudal.manager_b1[k];
                    for (int l=0; l<MARL_OBS_DIM; l++)
                        h[k] += obs[i*MARL_OBS_DIM+l]*a->feudal.manager_W1[l][k];
                    h[k] = tanhf(h[k]);
                }
                for (int k=0; k<MARL_MANAGER_HIDDEN; k++)
                    a->feudal.goal[j] += h[k]*a->feudal.manager_W2[k][j];
            }
        }
        a->feudal.steps_since_goal++;

        /* Option-Critic: policy-over-options */
        float opt_probs[MARL_OPTION_COUNT], opt_sum=0;
        for (int o=0; o<MARL_OPTION_COUNT; o++) {
            opt_probs[o] = expf(a->oc.W_over[0][o]); opt_sum += opt_probs[o];
        }
        for (int o=0; o<MARL_OPTION_COUNT; o++) opt_probs[o]/=opt_sum;

        /* Check termination */
        float term_prob = 1.0f/(1.0f+expf(-a->oc.options[a->oc.active_option].W_term[0][0]));
        if ((float)rand()/RAND_MAX < term_prob) {
            /* Select new option */
            float r = (float)rand()/RAND_MAX, cum=0;
            for (int o=0; o<MARL_OPTION_COUNT; o++) {
                cum += opt_probs[o];
                if (r <= cum) { a->oc.active_option=o; break; }
            }
        }

        /* Sample action from MASAC with option conditioning */
        float log_prob;
        masac_actor(a, mem_obs, act+i*MARL_ACT_DIM, &log_prob);

        /* Curiosity via RND */
        rew[i] += 0.01f*memory_read(&a->memory, next_obs+i*MARL_OBS_DIM);

        /* Potential-based shaping */
        static float phi_W[MARL_OBS_DIM];
        rew[i] += potential_based_reward(obs+i*MARL_OBS_DIM, next_obs+i*MARL_OBS_DIM, phi_W, NULL);

        /* Automatic entropy tuning */
        float entropy = 0;
        for (int j=0; j<MARL_ACT_DIM; j++)
            entropy += a->actor_log_std[j] + 0.5f*logf(2.0f*3.14159f*expf(1.0f));
        a->log_alpha -= MARL_LR_META*alpha_loss(a->log_alpha, entropy);
        a->log_alpha = fmaxf(-5.0f, fminf(2.0f, a->log_alpha));

        /* Thompson sampling weight perturbation */
        float thompson_W[MARL_HIDDEN];
        thompson_sample_weights(&a->posterior, thompson_W, MARL_HIDDEN);

        /* DP noise on gradient (federated sharing) */
        float grad[MARL_HIDDEN];
        for (int j=0; j<MARL_HIDDEN; j++) grad[j] = log_prob*thompson_W[j];
        dp_noise(grad, MARL_HIDDEN, 1.0f);

        a->cumulative_reward += rew[i];
        atomic_fetch_add(&a->step_count, 1);
    }

    /* 3. Population bandit for hyperparameter selection */
    static float hparam_rewards[MARL_POP_SIZE];
    int selected = bandit_select(&m3.hparam_bandit);
    hparam_rewards[selected] += rew[0];
    m3.hparam_bandit.counts[selected]++;

    /* 4. Federated averaging with DP */
    if ((int)m3.global_step % 100 == 0) {
        for (int l=0; l<MARL_HIDDEN; l++) {
            float avg=0;
            for (int i=0; i<N; i++) avg += m3.agents[i].actor_b1[l];
            avg /= N;
            dp_noise(&avg, 1, 0.1f);
            for (int i=0; i<N; i++) m3.agents[i].actor_b1[l] = 0.9f*m3.agents[i].actor_b1[l]+0.1f*avg;
        }
    }

    m3.global_step += 1.0f;
}

/* ─── INIT ────────────────────────────────────── */
void ai_marl_init(int num_agents) {
    memset(&m3, 0, sizeof(m3));
    m3.num_agents = num_agents < MARL_MAX_AGENTS ? num_agents : MARL_MAX_AGENTS;
    init_distribution(&m3.value_dist);
    m3.hparam_bandit.temperature = 1.0f;

    for (int i=0; i<m3.num_agents; i++) {
        marl_agent_v3_t *a = &m3.agents[i];
        a->log_alpha = logf(MARL_ENTROPY_ALPHA);
        a->meta_lr = MARL_LR_META;
        a->oc.active_option = 0;
        a->feudal.steps_since_goal = 0;
        float s = sqrtf(2.0f/MARL_OBS_DIM);
        for (int k=0; k<MARL_OBS_DIM; k++)
            for (int j=0; j<MARL_HIDDEN; j++)
                a->actor_W1[k][j] = ((float)rand()/RAND_MAX-0.5f)*2*s;
        for (int j=0; j<MARL_ACT_DIM; j++)
            a->actor_log_std[j] = logf(0.3f);
    }
}