/*
 * LEVIATHAN — ECHO (Tier 5, Swarm)
 * Lowest-cost heartbeat. Broadcasts a 12-byte "ECH0" packet so peers
 * know we are alive and can correlate our liveness with their own
 * observations. Smaller than a full GossipMessage — suitable for
 * high-frequency transmission between full gossip rounds.
 */

#include "../include/roles.h"

void lv_role_echo(void) {
    u8 echo[12];
    *(u32 *)(echo)      = 0x45434830;       /* "ECH0" */
    *(u32 *)(echo + 4)  = g_state.node_id;
    *(u32 *)(echo + 8)  = (u32)GetTickCount64();

    lv_c2_send(echo, sizeof(echo));
    lv_swarm_gossip(echo, sizeof(echo));
}
