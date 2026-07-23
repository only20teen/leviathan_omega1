/*
 * LEVIATHAN — ARCHITECT (Tier 1, Command)
 * Decides swarm topology for the next epoch. Tallies reliable vs
 * unreliable peers and proposes EXPAND / CONSOLIDATE to the swarm so
 * neighbors can adjust routing before the operator intervenes.
 *
 * Proposal shape (1 byte):
 *   0x01 EXPAND       — majority-reliable & low threat
 *   0x02 CONSOLIDATE  — high threat; retract topology
 */

#include "../include/roles.h"

void lv_role_architect(void) {
    u32 reliable = 0, total = 0;
    for (u32 i = 0; i < g_state.peer_count && i < LV_MAX_PEERS; i++) {
        Peer *p = &g_state.peers[i];
        if (p->reliability > 0.5f) reliable++;
        total++;
    }
    if (total == 0) return;

    u8 proposal[8];
    u32 plen = 0;

    if (reliable * 2 > total &&
        g_state.threat_level < 0.3f &&
        g_state.mode != MODE_DESTRUCTION) {
        proposal[plen++] = 0x01;     /* EXPAND */
    } else if (g_state.threat_level > 0.5f) {
        proposal[plen++] = 0x02;     /* CONSOLIDATE */
    } else {
        return;
    }

    *(u32 *)(proposal + plen) = g_state.node_id;
    plen += 4;

    lv_c2_send(proposal, plen);
}
