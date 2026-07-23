/*
 * LEVIATHAN — CRDT MERGE (Conflict-free Replicated Data Types)
 * Last-write-wins set merge between peers.
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_crdt_merge(u8 *local, u8 *remote, u32 len) {
    u32 i;
    if (!local || !remote || !len) return;
    /* OR merge — union semantics */
    for (i = 0; i < len; i++)
        local[i] |= remote[i];
}
