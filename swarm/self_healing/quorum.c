/*
 * LEVIATHAN — SELF-HEALING: QUORUM CHECK
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_quorum_check(void) {
    u32 i, alive = 0;
    for (i = 0; i < g_state.peer_count; i++) {
        u64 now = GetTickCount64();
        if ((now - g_state.peers[i].last_seen) < 300000) alive++;
    }
    if (alive < SW_QUORUM_THRESHOLD) {
        /* Lost quorum — go survival mode, wait for re-merge */
        g_state.mode = MODE_STEALTH;
    } else if (g_swarm_health.split_brain) {
        sw_split_brain_resolve();
    }
}
