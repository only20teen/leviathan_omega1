/*
 * LEVIATHAN — MESH TOPOLOGY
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

void sw_mesh_topology(void) {
    u32 i, j;
    u32 n = g_state.peer_count;
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            topo_link(i, j);
    g_swarm_topo.diameter = (n > 1) ? 1 : 0;
    g_swarm_topo.avg_path_len = 1.0f;
}
