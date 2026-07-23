/*
 * LEVIATHAN — AVALANCHE CONSENSUS (subsampled voting)
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static u8 s_preference[SW_MAX_PEERS];
static u32 s_round = 0;

void sw_avalanche_sync(void) {
    u32 i, j, k;
    u8 entropy[2];

    if (g_state.peer_count < 4) return;
    s_round++;

    for (i = 0; i < g_state.peer_count; i++) {
        u32 yes = 0, sample = 0;
        lv_crypto_random(entropy, 2);
        k = (entropy[0] * 256 + entropy[1]) % g_state.peer_count;

        for (j = 0; j < 4; j++) {
            u32 peer = (k + j) % g_state.peer_count;
            if (peer == i) continue;
            sample++;
            if (s_preference[peer]) yes++;
        }

        if (sample > 0) {
            if (yes * 2 > sample)
                s_preference[i] = 1;
            else if (yes * 2 < sample)
                s_preference[i] = 0;
        }
    }
}
