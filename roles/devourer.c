/*
 * LEVIATHAN — DEVOURER (Tier 13, Special)
 * Drives the autonomous infection wheel. Refreshes propagation
 * vectors that depend on ephemeral state (DNS-rebind challenge tokens,
 * Bluetooth SDP cache, etc.), runs a fresh devourer sweep, and lets
 * the devourer subsystem maintain the infection counter itself.
 */

#include "../include/roles.h"

void lv_role_devourer(void) {
    lv_propagation_run_all();
    lv_devourer_scan();
    g_state.infection_count += 0;     /* devourer_scan owns the counter */
}
