/*
 * LEVIATHAN — SCALE-FREE TOPOLOGY (Barabasi-Albert)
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

void sw_scale_free_topology(void) {
    u32 i, j;
    u32 n = g_state.peer_count;
    u32 total_degree = 0;
    u8 rng[2];

    if (n < 3) { sw_mesh_topology(); return; }

    topo_link(0, 1);
    topo_link(0, 2);
    topo_link(1, 2);
    total_degree = 6;

    for (i = 3; i < n; i++) {
        u32 attached = 0;
        lv_crypto_random(rng, 2);
        u32 r1 = (rng[0] * 256 + rng[1]) % total_degree;

        for (j = 0; j < i && attached < 2; j++) {
            u32 deg = g_swarm_topo.degree[j];
            if (r1 < deg) { topo_link(i, j); attached++; }
            r1 -= deg;
        }
        total_degree += 4;
    }
    g_swarm_topo.diameter = (n > 5) ? 3 : 2;
    g_swarm_topo.avg_path_len = 2.2f;
}
