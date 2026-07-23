/*
 * LEVIATHAN — PAXOS CONSENSUS (basic proposer/acceptor)
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

typedef struct {
    u64 promised_ballot;
    u64 accepted_ballot;
    u8  accepted_value;
} PaxosAcceptor;

static PaxosAcceptor s_acceptors[SW_MAX_PEERS];
static u64           s_proposal_num = 0;

static void sw_paxos_prepare(void) {
    u8 buf[16];
    u32 i;
    s_proposal_num++;
    *(u64*)buf = s_proposal_num;
    buf[8] = (u8)(g_state.node_id & 0xFF);

    for (i = 0; i < g_state.peer_count; i++)
        sw_send(SW_CHAN_QUIC, i, buf, 9);
}

void sw_paxos_tick(void) {
    /* simplistic: run one proposal every 8s */
    static u64 last_run = 0;
    u64 now = GetTickCount64();

    if (g_state.peer_count < 3) return;
    if (now - last_run < 8000) return;
    last_run = now;

    sw_paxos_prepare();
}
