/*
 * LEVIATHAN — BEE ALGORITHM
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_bee_optimize(void) {
    u32 i;
    u32 elite_count = g_state.peer_count / 5;
    if (elite_count == 0) elite_count = 1;
    /* Sort peers by reliability (selection pressure) */
    for (i = 0; i < g_state.peer_count; i++) {
        if (g_state.peers[i].reliability > 0.8f)
            sw_raft_append_entry(0x10, NULL, 0); /* recruit */
    }
}
