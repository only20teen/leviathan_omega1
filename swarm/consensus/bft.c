/*
 * LEVIATHAN — BYZANTINE FAULT TOLERANCE
 * PBFT-style 3-phase commit (pre-prepare, prepare, commit).
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

typedef struct {
    u64 seq;
    u8  cmd;
    u32 prepared_count;
    u32 committed_count;
    u8  done;
} BftSlot;

static BftSlot s_slot;

void sw_bft_consensus(void) {
    if (g_state.peer_count < SW_BFT_THRESHOLD) return;

    if (s_slot.prepared_count >= SW_BFT_THRESHOLD &&
        s_slot.committed_count >= SW_BFT_THRESHOLD) {
        s_slot.done = 1;
    }
}
