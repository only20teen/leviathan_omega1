/*
 * LEVIATHAN — DYNAMIC TOPOLOGY
 * Holds topology_init / rebuild, and dynamic topology builder.
 * Other topology builders are defined in their own files
 * (mesh.c, ring.c, star.c, tree.c, random_graph.c, scale_free.c, small_world.c).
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

void sw_topology_init(SwTopology type) {
    memset(&g_swarm_topo, 0, sizeof(g_swarm_topo));
    g_swarm_topo.type = type;
    switch (type) {
        case SW_TOPO_MESH:        sw_mesh_topology(); break;
        case SW_TOPO_RING:        sw_ring_topology(); break;
        case SW_TOPO_STAR:        sw_star_topology(); break;
        case SW_TOPO_TREE:        sw_tree_topology(); break;
        case SW_TOPO_RANDOM:      sw_random_graph_topology(); break;
        case SW_TOPO_SCALE_FREE:  sw_scale_free_topology(); break;
        case SW_TOPO_SMALL_WORLD: sw_small_world_topology(); break;
        case SW_TOPO_DYNAMIC:
        default:                  sw_dynamic_topology(); break;
    }
}

void sw_topology_rebuild(void) {
    sw_topology_init(g_swarm_topo.type);
}

void sw_dynamic_topology(void) {
    u32 i, j;
    u32 n = g_state.peer_count;
    for (i = 0; i < n; i++) {
        u32 best = (u32)-1;
        float best_score = -1.0f;
        for (j = 0; j < n; j++) {
            if (i == j) continue;
            float score = g_state.peers[j].reliability /
                          (1.0f + g_state.peers[j].latency_ms);
            if (score > best_score) {
                best_score = score;
                best = j;
            }
        }
        if (best != (u32)-1)
            topo_link(i, best);
    }
    g_swarm_topo.diameter = (n > 2) ? n - 2 : n;
    g_swarm_topo.avg_path_len = 1.5f;
}
