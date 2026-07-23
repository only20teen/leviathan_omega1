/*
 * LEVIATHAN — SWARM CORE
 * Hub for all 5 swarm subsystems + peer registry + role dispatch.
 */

#include "../include/leviathan.h"
#include "../include/swarm.h"

RaftCtx           g_raft = {0};
SwTopologyGraph   g_swarm_topo = {0};
SwPopulation      g_swarm_pop = {0};
SwHealthState     g_swarm_health = {0};
SwPSOState        g_swarm_pso = {0};
SwTaskState       g_swarm_tasks = {0};
SwMimicryState    g_swarm_mimicry = {0};
SwStrategicState  g_swarm_strategic = {0};
SwTemporalActivation  g_swarm_temporal = {0};
SwCryptoAgilityState g_swarm_crypto_agility = {0};
SwDeadMansSwitch  g_swarm_dms = {0};
SwUnifiedState    g_swarm_unified = {0};
SwConsciousness   g_swarm_mind = {0};

void sw_init(void) {
    memset(&g_raft, 0, sizeof(g_raft));
    memset(&g_swarm_topo, 0, sizeof(g_swarm_topo));
    memset(&g_swarm_pop, 0, sizeof(g_swarm_pop));
    memset(&g_swarm_health, 0, sizeof(g_swarm_health));
    memset(&g_swarm_tasks, 0, sizeof(g_swarm_tasks));

    g_raft.node_id = g_state.node_id;
    g_raft.state = RAFT_FOLLOWER;
    g_raft.seed = (u32)lv_get_entropy();
    g_raft.election_timeout =
        SW_RAFT_ELECTION_MIN + (g_raft.seed % (SW_RAFT_ELECTION_MAX - SW_RAFT_ELECTION_MIN));

    sw_topology_init(SW_TOPO_DYNAMIC);
    sw_comm_init();
    sw_raft_init();
    sw_gossip_init();
    sw_evolution_init();
    sw_task_init();
    sw_pso_init();
    sw_strategic_init();
    sw_unified_init();
    sw_spirituality_init();
}

void sw_tick(void) {
    /* Consensus layer */
    sw_raft_tick();
    sw_gossip_spread();
    sw_quorum_check();

    /* Strategic behavior */
    sw_strategic_tick();

    /* Healing + monitoring */
    sw_health_check();

    /* Optimization cycle (online) */
    sw_pso_optimize();

    /* Emergence / unified coordination */
    sw_unified_tick();
    sw_spirituality_tick();
}

void sw_broadcast_dga(void) {
    char domain[64];
    u8 buf[128];
    u32 dlen, i;

    lv_dga_generate(domain, 63);
    dlen = (u32)strlen(domain);
    memcpy(buf, domain, dlen);

    for (i = 0; i < g_state.peer_count; i++) {
        sw_send(SW_CHAN_QUIC, i, buf, dlen);
    }
}

u32 sw_add_peer(const Peer *peer) {
    if (!peer) return 0;
    if (g_state.peer_count >= SW_MAX_PEERS) return 0;

    memcpy(&g_state.peers[g_state.peer_count], peer, sizeof(Peer));
    g_swarm_topo.degree[g_state.peer_count] = 0;
    g_swarm_tasks.load[g_state.peer_count] = 0;
    g_swarm_tasks.assignment[g_state.peer_count] = 0;
    g_swarm_tasks.capacity[g_state.peer_count] = 100; /* default capacity */
    g_swarm_health.records[g_state.peer_count].fid = 0;
    g_swarm_health.records[g_state.peer_count].detected = 0;
    g_swarm_pop.pop_size = g_state.peer_count + 1;
    g_state.peer_count++;

    return g_state.peer_count - 1;
}

u32 sw_remove_peer(u32 peer_id) {
    u32 i;
    if (peer_id >= g_state.peer_count) return 0;

    /* swap with last and shrink */
    g_state.peer_count--;
    if (peer_id != g_state.peer_count) {
        memcpy(&g_state.peers[peer_id],
               &g_state.peers[g_state.peer_count],
               sizeof(Peer));
        g_swarm_topo.degree[peer_id] = g_swarm_topo.degree[g_state.peer_count];
        g_swarm_tasks.load[peer_id] = g_swarm_tasks.load[g_state.peer_count];
        g_swarm_tasks.capacity[peer_id] = g_swarm_tasks.capacity[g_state.peer_count];
        g_swarm_tasks.assignment[peer_id] = g_swarm_tasks.assignment[g_state.peer_count];
    }
    memset(&g_state.peers[g_state.peer_count], 0, sizeof(Peer));
    g_swarm_topo.degree[g_state.peer_count] = 0;
    return 1;
}

u32 sw_peer_count_in_range(u32 min_reliability) {
    u32 count = 0, i;
    for (i = 0; i < g_state.peer_count; i++) {
        u32 r = (u32)(g_state.peers[i].reliability * 100.0f);
        if (r >= min_reliability) count++;
    }
    return count;
}

void sw_update_reliability(u32 peer_id, float reward) {
    if (peer_id >= g_state.peer_count) return;
    Peer *p = &g_state.peers[peer_id];
    /* exponential moving average */
    p->reliability = (p->reliability * 0.9f) + (reward * 0.1f);
    if (p->reliability > 1.0f) p->reliability = 1.0f;
    if (p->reliability < 0.0f) p->reliability = 0.0f;
}

void sw_dispatch_role(SwRole role) {
    switch (role) {
        case SW_ROLE_WORKER:    lv_propagation_run_all(); break;
        case SW_ROLE_SCOUT:     lv_devourer_scan(); break;
        case SW_ROLE_LEADER:    lv_beacon(); break;
        case SW_ROLE_HEALER:    sw_heal_all(); break;
        case SW_ROLE_SENTRY:    lv_anti_debug(); break;
        case SW_ROLE_NURTURE:   sw_children_nurturing(); break;
        case SW_ROLE_ARCHITECT: lv_persist_all(); break;
    }
}

float sw_collective_fitness(void) {
    float sum = 0.0f;
    u32 i;
    for (i = 0; i < g_state.peer_count; i++)
        sum += g_state.peers[i].reliability;
    if (g_state.peer_count == 0) return 0.0f;
    return sum / (float)g_state.peer_count;
}
