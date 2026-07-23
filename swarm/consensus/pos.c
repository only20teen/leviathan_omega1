/*
 * LEVIATHAN — PROOF OF STAKE
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_pos_stake(void) {
    /* Select validator with highest reliability, weighted by stake */
    u32 i, best = 0;
    float best_score = 0.0f;
    for (i = 0; i < g_state.peer_count; i++) {
        float score = g_state.peers[i].reliability *
                      g_state.peers[i].priority;
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }
    /* best is the new leader */
    g_raft.node_id = (best == 0) ? g_state.node_id : g_state.peers[best].id[0];
}
