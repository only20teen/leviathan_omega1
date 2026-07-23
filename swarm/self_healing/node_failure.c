/*
 * LEVIATHAN — SELF-HEALING: NODE FAILURE HANDLER
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_node_failure_handler(u32 peer_id) {
    if (peer_id >= g_state.peer_count) return;
    SwHealthRecord *rec = &g_swarm_health.records[peer_id];
    rec->retry_count++;
    if (rec->retry_count > 3) {
        rec->detected = 1;
        /* Remove from topology, schedule replacement */
        g_swarm_topo.degree[peer_id] = 0;
    }
}
