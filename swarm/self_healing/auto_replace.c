/*
 * LEVIATHAN — SELF-HEALING: AUTO REPLACE
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_auto_replace(u32 failed_id) {
    if (failed_id >= g_state.peer_count) return;
    /* Trigger a recruitment scan to find a replacement peer */
    lv_devourer_scan();
    g_swarm_health.records[failed_id].recovered = 1;
    g_swarm_health.records[failed_id].replacement_id =
        g_state.peer_count + 1;
}
