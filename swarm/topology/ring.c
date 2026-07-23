/*
 * LEVIATHAN — RING TOPOLOGY
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static void topo_link(u32 a, u32 b) {
    if (a >= SW_MAX_PEERS || b >= SW_MAX_PEERS || a == b) return;
    u32 d = g_swarm_topo.degree[a];
    if (d >= SW_MAX_NEIGHBORS) return;
    g_swarm_topo.adjacency[a][d] = b;
    g_swarm_topo.degree[a]++;
    d = g_swarm_topo.degree[b];
    if (d >= SW_MAX_NEIGHBORS) return;
    g_swarm_topo.adjacency[b][d] = a;
    g_swarm_topo.degree[b]++;
}

void sw_ring_topology(void) {
    u32 i;
    u32 n = g_state.peer_count;
    if (n < 2) return;
    for (i = 0; i < n; i++)
        topo_link(i, (i + 1) % n);
    g_swarm_topo.diameter = n / 2;
    g_swarm_topo.avg_path_len = (float)n / 3.0f;
}
