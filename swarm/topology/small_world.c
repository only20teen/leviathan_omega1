/*
 * LEVIATHAN — SMALL-WORLD TOPOLOGY (Watts-Strogatz)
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

void sw_small_world_topology(void) {
    u32 i;
    u32 n = g_state.peer_count;
    float rewire_p = 0.1f;
    u8 r;

    if (n < 4) { sw_mesh_topology(); return; }

    for (i = 0; i < n; i++) {
        topo_link(i, (i + 1) % n);
        topo_link(i, (i + 2) % n);
    }
    for (i = 0; i < n; i++) {
        u32 k = (i + 1) % n;
        lv_crypto_random(&r, 1);
        if ((r / 255.0f) < rewire_p) {
            u8 r2;
            lv_crypto_random(&r2, 1);
            u32 new_target = r2 % n;
            if (new_target != i && new_target != k)
                g_swarm_topo.adjacency[i][0] = new_target;
        }
    }
    g_swarm_topo.diameter = (n > 8) ? (u32)logf((float)n / 2) : 2;
    g_swarm_topo.avg_path_len = logf((float)n) / logf(3.0f);
}
