/*
 * LEVIATHAN OMEGA — TWELVE LAYER COGNITIVE STACK HEADER
 *
 * 12 layers from quantum foam to omega convergence.
 * Each layer is a mathematical model of the same system.
 * Layers communicate via priority-routed messages.
 *
 * Layer -1: QUANTUM FOAM      — Hilbert space, superposition
 * Layer  0: PHYSICAL          — resource discovery, sensor I/O
 * Layer  1: REACTIVE          — threshold automata, reflexes
 * Layer  2: TACTICAL           — MDP, Q-learning
 * Layer  3: STRATEGIC          — game theory, minimax, Nash
 * Layer  4: CONSCIOUSNESS      — IIT, self-model, metacognition
 * Layer  5: COLLECTIVE         — Byzantine consensus, gossip
 * Layer  6: TRANSCENDENT       — TDA, persistent homology
 * Layer  7: TEMPORAL           — Kalman filter, Granger causality
 * Layer  8: DIMENSIONAL        — category theory, functors
 * Layer  9: MULTIVERSAL        — counterfactual possible worlds
 * Layer 10: VOID               — empty set, von Neumann hierarchy
 * Layer 11: OMEGA              — fixed-point convergence
 */

#ifndef SEVEN_LAYERS_H
#define SEVEN_LAYERS_H

#include "leviathan.h"

/* ═══════ Layer Indices ═══════ */
#define LAYER_QUANTUM      (-1)
#define LAYER_PHYSICAL     0
#define LAYER_REACTIVE     1
#define LAYER_TACTICAL     2
#define LAYER_STRATEGIC    3
#define LAYER_CONSCIOUS    4
#define LAYER_COLLECTIVE   5
#define LAYER_TRANSCENDENT 6
#define LAYER_TEMPORAL     7
#define LAYER_DIMENSIONAL  8
#define LAYER_MULTIVERSAL  9
#define LAYER_VOID         10
#define LAYER_OMEGA        11
#define LAYER_COUNT        13  /* -1 through 11 */

#define LAYER_MAX_STATE    32
#define LAYER_QUEUE_SIZE   64
#define LAYER_MAX_PEERS    512
#define LAYER_ACTIONS      16
#define LAYER_STATES       256

/* ═══════ Message Protocol ═══════ */

typedef enum {
    MSG_UPWARD = 0,     /* abstraction: layer N → N+1 */
    MSG_DOWNWARD,       /* instantiation: layer N → N-1 */
    MSG_LATERAL,        /* same-layer */
    MSG_BROADCAST       /* to all layers */
} MsgDirection;

typedef enum {
    PRIO_CRITICAL = 0,  /* threat detected, immediate */
    PRIO_HIGH,          /* important operational */
    PRIO_NORMAL,        /* routine */
    PRIO_LOW            /* background */
} MsgPriority;

/* Message types — shared across layers */
typedef enum {
    MSG_THREAT_DETECTED = 0,
    MSG_OPPORTUNITY_FOUND,
    MSG_REFLEX_TRIGGERED,
    MSG_ACTION_SELECTED,
    MSG_STRATEGY_UPDATE,
    MSG_AWARENESS_CHANGE,
    MSG_CONSENSUS_REQUEST,
    MSG_CONSENSUS_VALUE,
    MSG_PATTERN_FOUND,
    MSG_PREDICTION,
    MSG_ANALOGY,
    MSG_COUNTERFACTUAL,
    MSG_VOID_GENERATE,
    MSG_OMEGA_CONVERGE,
    MSG_TICK,
    MSG_SHUTDOWN,
    MSG_TYPE_COUNT
} MsgType;

typedef struct {
    i8   from_layer;          /* source (-1..11) */
    i8   to_layer;            /* destination (-1..11), -1=broadcast */
    MsgDirection dir;
    MsgPriority priority;
    MsgType type;
    u32  length;              /* payload length */
    u8   payload[256];        /* message data */
    u64  timestamp;           /* when sent (tick) */
    u64  trace_id;            /* for debugging */
} LayerMsg;

/* ═══════ Message Queue (Binary Heap) ═══════ */

typedef struct {
    LayerMsg msgs[LAYER_QUEUE_SIZE];
    u32 count;
} LayerMsgQueue;

void msgq_init(LayerMsgQueue *q);
void msgq_push(LayerMsgQueue *q, const LayerMsg *m);
int  msgq_pop(LayerMsgQueue *q, LayerMsg *out);  /* 1 if got msg, 0 if empty */

/* ═══════ Layer State Structs ═══════ */

/* Layer -1: Quantum Foam — superposition of possible states */
typedef struct {
    float amplitudes[LAYER_MAX_STATE];  /* |psi> = sum alpha_i |s_i> */
    float density_matrix_diag[LAYER_MAX_STATE];  /* rho_ii = |alpha_i|^2 */
    float von_neumann_entropy;  /* S = -Tr(rho log rho) */
    float coherence;            /* quantum coherence measure */
    int   collapsed;            /* has state been observed/collapsed */
    u32   active_branches;      /* number of superposed states */
} LayerQuantumState;

/* Layer 0: Physical — hardware/resources */
typedef struct {
    u32  cpu_cores;
    u64  mem_total;
    u64  mem_available;
    u32  net_interfaces;
    float cpu_load;            /* 0..1 */
    float mem_pressure;        /* 0..1 */
    float thermal_state;       /* 0=cool, 1=critical */
    float net_bandwidth;       /* Mbps available */
    u64  boot_timestamp;
    float resource_vector[8];  /* normalized resource vector */
} Layer0State;

/* Layer 1: Reactive — threshold automata, reflexes */
typedef enum {
    REFLEX_NONE = 0,
    REFLEX_FLEE,       /* threat > 0.8 → stealth, stop beacon */
    REFLEX_FIGHT,      /* threat 0.6-0.8 → kill EDR, harden */
    REFLEX_FEED,       /* opportunity > 0.7 → spread, scan */
    REFLEX_HIDE,       /* threat 0.4-0.6 → reduce traffic */
    REFLEX_BLOOM,      /* opportunity > 0.9 → aggressive expansion */
    REFLEX_COUNT
} ReflexType;

typedef struct {
    float threat_stimulus;       /* 0..1 */
    float opportunity_stimulus;   /* 0..1 */
    float reflex_thresholds[REFLEX_COUNT];  /* firing thresholds */
    float inhibition_lateral;    /* winner-take-all inhibition */
    float leaky_integrator[REFLEX_COUNT];   /* dx/dt = -x + sigma(Ws - theta) */
    ReflexType active_reflex;
    u64  last_reflex_time;
} Layer1State;

/* Layer 2: Tactical — MDP, Q-learning */
typedef struct {
    float q_table[LAYER_STATES][LAYER_ACTIONS];  /* S × A */
    float learning_rate;       /* alpha */
    float discount_factor;     /* gamma */
    float exploration_eps;     /* epsilon (epsilon-greedy) */
    u32  current_state;        /* s_t */
    u8   current_action;       /* a_t */
    float last_reward;         /* r_t */
    u32  episode_count;
} Layer2State;

/* Layer 3: Strategic — game theory */
typedef struct {
    float payoff_matrix[LAYER_ACTIONS][LAYER_ACTIONS];  /* M[i][j] */
    float mixed_strategy[LAYER_ACTIONS];   /* p* (our distribution) */
    float adversary_model[LAYER_ACTIONS];  /* q (estimated opponent) */
    u32  planning_horizon;     /* steps ahead */
    float risk_tolerance;      /* 0=conservative, 1=aggressive */
    float minimax_value;       /* max_i min_j M[i][j] */
} Layer3State;

/* Layer 4: Consciousness — IIT, self-model */
typedef struct {
    float phi;                 /* integrated information */
    float self_model[LAYER_MAX_STATE];  /* internal self-representation */
    float metacognition;       /* confidence in own assessment */
    float attention_focus;     /* index of attended feature */
    float awareness_level;     /* 0=unconscious, 1=aware */
    u64  introspection_count;
    float self_model_history[8][LAYER_MAX_STATE]; /* recursive self-models */
} Layer4State;

/* Layer 5: Collective — swarm consensus */
typedef struct {
    u32  peer_count;
    u32  consensus_round;
    float consensus_value;     /* agreed state */
    float peer_estimates[LAYER_MAX_PEERS];
    u8   byzantine_suspected[LAYER_MAX_PEERS];
    float gossip_rate;         /* messages per round */
    u32  faulty_count;         /* f < n/3 */
} Layer5State;

/* Layer 6: Transcendent — TDA, persistent homology */
typedef struct {
    float betti_numbers[3];   /* beta_0, beta_1, beta_2 */
    float persistence_diagram[64][2];  /* (birth, death) pairs */
    u32   manifold_dimension;  /* intrinsic dim */
    float abstraction_level;   /* 0..1 */
    float point_cloud[64][8];  /* embedded state-space points */
} Layer6State;

/* Layer 7: Temporal — Kalman, causality */
typedef struct {
    float kalman_state[16];         /* x_hat */
    float kalman_covar[16][16];     /* P (covariance) */
    float kalman_gain[16][16];      /* K */
    float prediction_horizon;       /* seconds ahead */
    float causal_graph[16][16];     /* Granger causality weights */
    u64  timeline_length;
    float history[256];            /* recent state trajectory */
} Layer7State;

/* Layer 8: Dimensional — category theory */
typedef struct {
    u32  source_category;     /* domain being mapped from */
    u32  target_category;     /* domain being mapped to */
    float functor_strength;   /* structure preservation measure */
    float analogy_confidence;
    u32  mappings_active;
    float morphism_weights[16][16];  /* morphism adjacency */
} Layer8State;

/* Layer 9: Multiversal — counterfactual worlds */
typedef struct {
    u32  active_worlds;       /* parallel scenarios tracked */
    float world_utilities[64]; /* U(w) */
    u32  current_world;       /* actual world index */
    float branching_factor;    /* children per decision */
    float pruning_threshold;   /* min utility to keep */
    float counterfactual_probs[64];  /* P(Y|do(X)) */
} Layer9State;

/* Layer 10: Void — empty set, potentiality */
typedef struct {
    float entropy;            /* Shannon entropy (max=undecided) */
    u32   von_neumann_rank;    /* level in V hierarchy */
    float nothingness;         /* 1=void, 0=actualized */
    u32   generations;         /* structures created from void */
    float potential_states[LAYER_MAX_STATE]; /* seeds of new ideas */
} Layer10State;

/* Layer 11: Omega — fixed-point convergence */
typedef struct {
    float fixed_point[LAYER_MAX_STATE];  /* x* */
    float convergence_rate;
    float distance_to_omega;   /* ||x - x*|| */
    int   converged;
    u64   iterations;
    float trajectory[32][LAYER_MAX_STATE];  /* path toward x* */
} Layer11State;

/* ═══════ Global Cognitive Stack State ═══════ */

typedef struct {
    LayerMsgQueue queues[LAYER_COUNT];  /* one queue per layer */
    LayerQuantumState quantum;          /* layer -1 */
    Layer0State  physical;              /* layer 0 */
    Layer1State  reactive;              /* layer 1 */
    Layer2State  tactical;              /* layer 2 */
    Layer3State  strategic;             /* layer 3 */
    Layer4State  conscious;             /* layer 4 */
    Layer5State  collective;            /* layer 5 */
    Layer6State  transcendent;          /* layer 6 */
    Layer7State  temporal;              /* layer 7 */
    Layer8State  dimensional;           /* layer 8 */
    Layer9State  multiversal;           /* layer 9 */
    Layer10State void_state;            /* layer 10 */
    Layer11State omega;                 /* layer 11 */
    u64  global_tick;
    int  initialized;
    u64  next_trace_id;
} CognitiveStack;

extern CognitiveStack g_cog;

/* ═══════ API ═══════ */

/* Stack lifecycle */
void cognitive_stack_init(void);
void cognitive_stack_tick(void);    /* called once per main loop iteration */
void cognitive_stack_shutdown(void);

/* Message routing */
void layer_send(const LayerMsg *msg);
void layer_send_up(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio);
void layer_send_down(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio);
void layer_broadcast(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio);

/* Per-layer init + process */
void layer_neg1_quantum_init(void);
void layer_neg1_quantum_process(void);

void layer0_physical_init(void);
void layer0_physical_process(void);

void layer1_reactive_init(void);
void layer1_reactive_process(void);

void layer2_tactical_init(void);
void layer2_tactical_process(void);

void layer3_strategic_init(void);
void layer3_strategic_process(void);

void layer4_consciousness_init(void);
void layer4_consciousness_process(void);

void layer5_collective_init(void);
void layer5_collective_process(void);

void layer6_transcendent_init(void);
void layer6_transcendent_process(void);

void layer7_temporal_init(void);
void layer7_temporal_process(void);

void layer8_dimensional_init(void);
void layer8_dimensional_process(void);

void layer9_multiversal_init(void);
void layer9_multiversal_process(void);

void layer10_void_init(void);
void layer10_void_process(void);

void layer11_omega_init(void);
void layer11_omega_process(void);

/* Integration */
void layer_integration_init(void);
void layer_integration_tick(void);

/* Consciousness depth meter (compute Phi) */
float consciousness_depth_compute(void);

/* Shared math helpers */
float layer_math_dot(const float *a, const float *b, u32 n);
void  layer_math_matvec(const float *M, const float *v, float *out, u32 rows, u32 cols);
float layer_math_sigmoid(float x);
float layer_math_relu(float x);
float layer_math_entropy(const float *p, u32 n);
void  layer_math_softmax(float *v, u32 n);
float layer_math_l2norm(const float *a, u32 n);
void  layer_math_normalize(float *v, u32 n);
float layer_math_median(float *v, u32 n);

/* Legacy entry (renamed internally) */
void seven_layers_main(void);

#endif /* SEVEN_LAYERS_H */
