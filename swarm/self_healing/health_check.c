/*
 * LEVIATHAN — SELF-HEALING: HEALTH CHECK + BYZANTINE RECOVERY
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_health_check(void) {
    u32 i;
    u64 now = GetTickCount64();
    for (i = 0; i < g_state.peer_count; i++) {
        SwHealthRecord *rec = &g_swarm_health.records[i];
        u64 last = g_state.peers[i].last_seen;
        u64 age = now - last;
        if (age > 300000) { /* 5 min silence = failure */
            rec->fid = i;
            rec->detected = 1;
            g_swarm_health.active_failures++;
            sw_node_failure_handler(i);
        }
    }
    g_swarm_health.last_quorum_check = now;
}

void sw_byzantine_recovery(void) {
    u32 i, bad_count = 0;
    for (i = 0; i < g_state.peer_count; i++) {
        if (g_state.peers[i].reliability < 0.2f) {
            g_swarm_health.records[i].fid = i;
            g_swarm_health.records[i].detected = 1;
            bad_count++;
        }
    }
    g_swarm_health.byzantine_count = bad_count;
    if (bad_count > g_state.peer_count / 3) {
        /* Too many byzantine — reset all session keys */
        lv_crypto_session_start();
    }
}

void sw_heal_all(void) {
    sw_health_check();
    sw_byzantine_recovery();
    sw_quorum_check();
    {
        u32 i;
        for (i = 0; i < g_swarm_health.active_failures; i++) {
            if (g_swarm_health.records[i].detected)
                sw_auto_replace(g_swarm_health.records[i].fid);
        }
    }
    if (g_swarm_health.split_brain) sw_split_brain_resolve();
}
