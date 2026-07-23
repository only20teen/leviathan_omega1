/*
 * LEVIATHAN — UEFI PHANTOM (Tier 6, Hardware/FW)
 * UEFI DXE-phase persistence orchestrator. Each tick:
 *   1. Verifies the UEFI persistence primitive is reachable.
 *   2. Invokes lv_persist_uefi_dxe to refresh the DXE driver entry.
 *   3. Counts therewrite as a mod_count increment so peers can see
 *      churn via gossip.
 *
 * If the UEFI subsystem is missing on the host, this tick is free.
 */

#include "../include/roles.h"

void lv_role_uefi_phantom(void) {
    /* Skip during DESTRUCTION — we don't want to flash firmware while
     * the host is being actively decommissioned. */
    if (g_state.mode == MODE_DESTRUCTION) return;

    lv_persist_uefi_dxe();
    g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
}
