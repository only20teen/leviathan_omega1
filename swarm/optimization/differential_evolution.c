/*
 * LEVIATHAN — DIFFERENTIAL EVOLUTION
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_differential_evolution(void) {
    u32 i, j, k;
    u8 r;
    for (i = 0; i < g_state.peer_count; i++) {
        lv_crypto_random(&r, 1);
        u32 a = r % g_state.peer_count;
        lv_crypto_random(&r, 1);
        u32 b = r % g_state.peer_count;
        lv_crypto_random(&r, 1);
        u32 c = r % g_state.peer_count;
        if (a == b || b == c || a == c || a == i) continue;
        float candidate = g_state.peers[a].reliability +
            0.5f * (g_state.peers[b].reliability - g_state.peers[c].reliability);
        if (candidate > g_state.peers[i].reliability)
            g_state.peers[i].reliability = candidate;
    }
}
