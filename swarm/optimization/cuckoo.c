/*
 * LEVIATHAN — CUCKOO SEARCH
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_cuckoo_optimize(void) {
    u32 i;
    u8 r;
    /* Replace worst peers with random new solutions (levy flight) */
    for (i = 0; i < g_state.peer_count; i++) {
        lv_crypto_random(&r, 1);
        if (g_state.peers[i].reliability < 0.3f && (r / 255.0f) < 0.25f) {
            lv_crypto_random(&r, 1);
            g_state.peers[i].reliability = r / 255.0f;
        }
    }
}
