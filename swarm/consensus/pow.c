/*
 * LEVIATHAN — PROOF OF WORK (hashcash-style leader election)
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static u8 s_pow_target = 0x00; /* 8 leading zero bits */

void sw_pow_mine(void) {
    u8 buf[64];
    u8 hash[SHA3_512_BYTES];
    u32 nonce = 0;
    int found;
    u32 i;

    *(u64*)buf = g_state.node_id;
    *(u64*)(buf + 8) = GetTickCount64();

    do {
        *(u32*)(buf + 16) = nonce;
        sha3_512(buf, 20, hash);
        found = (hash[0] == s_pow_target && hash[1] == s_pow_target);
        nonce++;
    } while (!found && nonce != 0);

    if (found) sw_raft_become_leader();

    /* broadcast proof */
    for (i = 0; i < g_state.peer_count; i++)
        sw_send(SW_CHAN_QUIC, i, buf, 20);
}
