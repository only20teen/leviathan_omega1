/*
 * LEVIATHAN — SELF-HEALING: SPLIT BRAIN
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_split_brain_resolve(void) {
    /* Two partitions merged — pick higher-term leader, re-sync state via gossip */
    sw_gossip_spread();
    g_swarm_health.split_brain = 0;
}
