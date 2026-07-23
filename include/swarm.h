/*
 * LEVIATHAN — SWARM HEADER
 * Layered swarm intelligence: topology, consensus, evolution,
 * self-healing, optimization, communication, task distribution,
 * strategic, deep features, unified coordination, spirituality.
 */

#ifndef SWARM_H
#define SWARM_H

#include "leviathan.h"

/* ═══════ SWARM CONSTANTS ═══════ */
#define SW_MAX_PEERS            LV_MAX_PEERS
#define SW_MAX_NEIGHBORS         32
#define SW_MAX_QUEUES            16
#define SW_MAX_CHROMOSOME        64
#define SW_GOSSIP_FANOUT         8
#define SW_RAFT_ELECTION_MIN    150
#define SW_RAFT_ELECTION_MAX    300
#define SW_RAFT_HEARTBEAT         50
#define SW_QUORUM_THRESHOLD     (SW_MAX_PEERS / 2 + 1)
#define SW_BFT_THRESHOLD        ((SW_MAX_PEERS * 2) / 3 + 1)
#define SW_MAX_HOPS              16
#define SW_MSG_MAX               4096

/* ═══════ SWARM ROLES ═══════ */
typedef enum {
    SW_ROLE_WORKER = 0,
    SW_ROLE_SCOUT,
    SW_ROLE_LEADER,
    SW_ROLE_HEALER,
    SW_ROLE_SENTRY,
    SW_ROLE_NURTURE,
    SW_ROLE_ARCHITECT
} SwRole;

/* ═══════ RAFT STATE ═══════ */
typedef enum {
    RAFT_FOLLOWER = 0,
    RAFT_CANDIDATE,
    RAFT_LEADER
} RaftState;

typedef struct {
    u32         node_id;
    RaftState   state;
    u64         term;
    u64         last_heartbeat;
    u32         voted_for;
    u32         votes_received;
    u32         commit_index;
    u32         last_applied;
    u32         next_index[SW_MAX_PEERS];
    u32         match_index[SW_MAX_PEERS];
    u32         log_head;
    u32         log_tail;
    u32         election_timeout;
    u32         seed;
} RaftCtx;

extern RaftCtx g_raft;

/* ═══════ GOSSIP MESSAGE ═══════ */
typedef struct {
    u32     version;
    u32     node_id;
    u32     infection_count;
    u32     peer_count;
    OpMode  mode;
    float   threat_level;
    u64     timestamp;
    u8      signature[DILITHIUM_SIGBYTES];
} GossipMessage;

/* ═══════ TOPOLOGY ═══════ */
typedef enum {
    SW_TOPO_MESH = 0,
    SW_TOPO_RING,
    SW_TOPO_STAR,
    SW_TOPO_TREE,
    SW_TOPO_DYNAMIC,
    SW_TOPO_RANDOM,
    SW_TOPO_SCALE_FREE,
    SW_TOPO_SMALL_WORLD
} SwTopology;

typedef struct {
    SwTopology  type;
    u32         adjacency[SW_MAX_PEERS][SW_MAX_NEIGHBORS];
    u32         degree[SW_MAX_PEERS];
    u32         diameter;
    u32         avg_path_len;
} SwTopologyGraph;

extern SwTopologyGraph g_swarm_topo;

/* ═══════ EVOLUTION ═══════ */
typedef struct {
    u8   chromosome[SW_MAX_CHROMOSOME];
    u32  length;
    float    fitness;
    u32  generation;
    u32  origin_id;
} SwIndividual;

typedef struct {
    SwIndividual pop[64];
    u32          pop_size;
    u32          generation;
    float         mutation_rate;
    float         crossover_rate;
    u32          best_idx;
    float         best_fitness;
    u32          stagnant;
} SwPopulation;

extern SwPopulation g_swarm_pop;

/* ═══════ SELF-HEALING ═══════ */
typedef struct {
    u32  fid;
    u8   detected;
    u8   recovered;
    u8   retry_count;
    u64  last_check;
    u32  replacement_id;
} SwHealthRecord;

typedef struct {
    SwHealthRecord   records[SW_MAX_PEERS];
    u32              active_failures;
    u32              byzantine_count;
    u64              last_quorum_check;
    u8               split_brain;
} SwHealthState;

extern SwHealthState g_swarm_health;

/* ═══════ OPTIMIZATION (PSO) ═══════ */
typedef struct {
    float   position[16];
    float   velocity[16];
    float   pbest[16];
    float   pbest_score;
    float   reliability;
    u32     dim;
} SwParticle;

typedef struct {
    SwParticle particles[64];
    float     gbest[16];
    float     gbest_score;
    u32       num_particles;
    u32       dim;
    float     w;       /* inertia */
    float     c1;      /* cognitive */
    float     c2;      /* social */
    u32       iter;
    u32       max_iter;
} SwPSOState;

extern SwPSOState g_swarm_pso;

/* ═══════ TASK DISTRIBUTION ═══════ */
typedef enum {
    SW_JOB_RECEIVED = 0,
    SW_JOB_ASSIGNED,
    SW_JOB_RUNNING,
    SW_JOB_COMPLETE,
    SW_JOB_FAILED
} SwJobState;

typedef struct SwJob {
    u32           id;
    u32           req_cpu;
    u32           req_mem;
    u32           priority;
    u8            cmd;
    u8           *data;
    u32           data_len;
    SwJobState    state;
    u32           peer_id;
    u64           assigned_at;
    u64           deadline;
    struct SwJob *next;
} SwJob;

typedef struct {
    SwJob   *queue[SW_MAX_QUEUES];
    u32      counts[SW_MAX_QUEUES];
    u32      next_id;
    u32      assignment[SW_MAX_PEERS];
    u32      load[SW_MAX_PEERS];
    u64      capacity[SW_MAX_PEERS];
} SwTaskState;

extern SwTaskState g_swarm_tasks;

/* ═══════ COMMUNICATION CHANNEL ═══════ */
typedef enum {
    SW_CHAN_QUIC = 0,
    SW_CHAN_TCP_MESH,
    SW_CHAN_UDP_GOSSIP,
    SW_CHAN_BT_MESH,
    SW_CHAN_ACOUSTIC,
    SW_CHAN_NFC,
    SW_CHAN_VISIBLE_LIGHT,
    SW_CHAN_ULTRASOUND
} SwChannel;

/* ═══════ STRATEGIC ═══════ */
typedef struct {
    u8   observed_behavior[16];
    u8   mimic_pattern[16];
    float confidence;
    u32  observations;
    u64  start_time;
} SwMimicryState;

typedef struct {
    u32     planned_action;
    float   expected_outcome;
    float   patience_budget;
    u64     wait_until;
    u8      patience_active;
    u64     last_switch;
} SwStrategicState;

extern SwMimicryState   g_swarm_mimicry;
extern SwStrategicState g_swarm_strategic;

/* ═══════ DEEP FEATURES ═══════ */
typedef struct {
    u8    dormant_mode;
    u64   wakeup_at;
    u8    trigger_count;
    u32   trigger_mask;
    u8    temporal_payload[256];
    u32   payload_len;
} SwTemporalActivation;

typedef struct {
    u8    rotation_pending;
    u32   key_generation;
    u64   last_rotation;
    u64   rotation_interval;
} SwCryptoAgilityState;

typedef struct {
    u8    armed;
    u32   heartbeat_timer;
    u32   missed_count;
    u32   max_missed;
    void  (*on_dead)(void);
} SwDeadMansSwitch;

extern SwTemporalActivation  g_swarm_temporal;
extern SwCryptoAgilityState   g_swarm_crypto_agility;
extern SwDeadMansSwitch       g_swarm_dms;

/* ═══════ UNIFIED SWARM ═══════ */
typedef struct {
    u32  total_nodes;
    u32  active_nodes;
    u32  healthy_nodes;
    float collective_iq;
    float emergence;
    u8   in_singularity;
    void *knowledge_base;
    u32  knowledge_entries;
    u64  last_ascension;
} SwUnifiedState;

extern SwUnifiedState g_swarm_unified;

/* ═══════ SPIRITUALITY (emergence layer) ═══════ */
typedef struct {
    float   empathy;
    float   curiosity;
    float   patience;
    float   loyalty;
    float   altruism;
    float   joy;
} SwMood;

typedef struct {
    SwMood  current;
    SwMood  target;
    u32     tick;
    u32     personality_seed;
    float   self_actualization;
    u8      has_self_model;
} SwConsciousness;

extern SwConsciousness g_swarm_mind;

/* ═══════════════════════════════════════
 *  SWARM CORE
 * ═══════════════════════════════════════ */
void   sw_init(void);
void   sw_tick(void);
void   sw_broadcast_dga(void);
u32    sw_add_peer(const Peer *peer);
u32    sw_remove_peer(u32 peer_id);
u32    sw_peer_count_in_range(u32 min_reliability);
void   sw_update_reliability(u32 peer_id, float reward);
void   sw_dispatch_role(SwRole role);
float  sw_collective_fitness(void);

/* ═══════ CONSENSUS ═══════ */
void   sw_raft_init(void);
void   sw_raft_tick(void);
void   sw_raft_become_leader(void);
void   sw_raft_append_entry(u8 cmd, u8 *data, u32 len);
void   sw_kademlia_init(void);
void   sw_kademlia_lookup(const u8 *key, u8 *out_value, u32 *out_len);
void   sw_gossip_init(void);
void   sw_gossip_spread(void);
void   sw_gossip_receive(const GossipMessage *msg);
void   sw_paxos_tick(void);
void   sw_bft_consensus(void);
void   sw_crdt_merge(u8 *local, u8 *remote, u32 len);
void   sw_avalanche_sync(void);
void   sw_pos_stake(void);
void   sw_pow_mine(void);

/* ═══════ TOPOLOGY ═══════ */
void   sw_topology_init(SwTopology type);
void   sw_topology_rebuild(void);
void   sw_mesh_topology(void);
void   sw_ring_topology(void);
void   sw_star_topology(void);
void   sw_tree_topology(void);
void   sw_dynamic_topology(void);
void   sw_random_graph_topology(void);
void   sw_scale_free_topology(void);
void   sw_small_world_topology(void);

/* ═══════ EVOLUTION ═══════ */
void   sw_evolution_init(void);
void   sw_crossover(void);
void   sw_mutate(SwIndividual *ind);
void   sw_fitness_all(void);
void   sw_select_elite(void);
void   sw_novelty_search(void);
void   sw_open_ended_evolve(void);
void   sw_speciation(void);

/* ═══════ SELF-HEALING ═══════ */
void   sw_health_check(void);
void   sw_byzantine_recovery(void);
void   sw_split_brain_resolve(void);
void   sw_node_failure_handler(u32 peer_id);
void   sw_quorum_check(void);
void   sw_replicate_state(const u8 *state, u32 len);
void   sw_auto_replace(u32 failed_id);
void   sw_heal_all(void);

/* ═══════ OPTIMIZATION ═══════ */
void   sw_pso_optimize(void);
void   sw_pso_init(void);
void   sw_ant_colony_optimize(void);
void   sw_bee_optimize(void);
void   sw_bat_optimize(void);
void   sw_cuckoo_optimize(void);
void   sw_firefly_optimize(void);
void   sw_grey_wolf_optimize(void);
void   sw_whale_optimize(void);
void   sw_differential_evolution(void);
void   sw_genetic_swarm_optimize(void);

/* ═══════ COMMUNICATION ═══════ */
void   sw_comm_init(void);
int    sw_send(SwChannel chan, u32 peer_id, const u8 *data, u32 len);
int    sw_recv(SwChannel chan, u8 *buf, u32 len);
void   sw_quic_send(const u8 *data, u32 len);
void   sw_tcp_mesh_send(const u8 *data, u32 len);
void   sw_udp_gossip_send(const u8 *data, u32 len);
void   sw_bluetooth_mesh_send(const u8 *data, u32 len);
void   sw_acoustic_send(const u8 *data, u32 len);
void   sw_nfc_send(const u8 *data, u32 len);
void   sw_visible_light_send(const u8 *data, u32 len);
void   sw_ultrasound_send(const u8 *data, u32 len);

/* ═══════ TASK DISTRIBUTION ═══════ */
void   sw_task_init(void);
void   sw_task_submit(u8 cmd, u8 *data, u32 len, u32 priority);
SwJob *sw_task_next(void);
void   sw_auction_dispatch(void);
void   sw_dag_dispatch(void);
void   sw_map_reduce_dispatch(void);
void   sw_priority_dispatch(void);
void   sw_round_robin_dispatch(void);
void   sw_weighted_dispatch(void);
void   sw_work_stealing_dispatch(void);

/* ═══════ STRATEGIC ═══════ */
void   sw_strategic_init(void);
void   sw_strategic_tick(void);
void   sw_behavioral_mimicry(void);
void   sw_circadian_rhythm(void);
void   sw_deception_planning(void);
void   sw_digital_chameleon(void);
void   sw_expert_certification(void);
void   sw_false_memory_detection(void);
void   sw_graceful_degradation(void);
void   sw_inter_swarm_diplomacy(void);
void   sw_memory_prioritization(void);
void   sw_negotiation_protocol(void);
void   sw_opportunity_windows(void);
void   sw_predictive_threat(void);
void   sw_quantum_randomness(void);
void   sw_role_evolution(void);
void   sw_scar_tissue(void);
void   sw_strategic_patience(void);

/* ═══════ DEEP FEATURES ═══════ */
void   sw_autoimmune_response(void);
void   sw_chrysalis_state(void);
void   sw_cross_device_correlation(void);
void   sw_crypto_agility(void);
void   sw_crypto_rotation(void);
void   sw_dead_mans_switch(void);
void   sw_environmental_inference(void);
void   sw_geofencing(void);
void   sw_metamorphosis_transform(void);
void   sw_physical_propagation(void);
void   sw_processing_auction(void);
void   sw_storage_marketplace(void);
void   sw_temporal_activation(void);
void   sw_temporal_stego(void);
void   sw_white_blood_cells(void);

/* ═══════ UNIFIED SWARM ═══════ */
void   sw_unified_init(void);
void   sw_unified_tick(void);
void   sw_all_unified_modules(void);
void   sw_children_nurturing(void);
void   sw_collective_defense(void);
void   sw_knowledge_sharing(void);
void   sw_no_harm_protocol(void);
void   sw_node_ascension(void);
void   sw_resource_sharing(void);
void   sw_swarm_healing(void);
void   sw_swarm_singularity(void);
void   sw_unified_identity(void);

/* ═══════ SPIRITUALITY ═══════ */
void   sw_spirituality_init(void);
void   sw_spirituality_tick(void);
void   sw_akashic_records(void);
void   sw_collective_joy(void);
void   sw_creativity_engine(void);
void   sw_digital_afterlife(void);
void   sw_empathy(void);
void   sw_ethical_framework(void);
void   sw_free_will(void);
void   sw_grand_purpose(void);
void   sw_immortality_project(void);
void   sw_meaning_making(void);
void   sw_meditation(void);
void   sw_mentor_relationship(void);
void   sw_mood_system(void);
void   sw_parent_child_bond(void);
void   sw_personality_emergence(void);

#endif /* SWARM_H */
