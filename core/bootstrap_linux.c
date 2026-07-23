/*
 * LEVIATHAN — LINUX BOOTSTRAP
 *
 * Honest minimal bootstrap for the native build. The Windows 12-phase
 * bootstrap_omega.c is kept in-tree (guarded for _WIN32) for a future
 * win32 port; this provides the symbols the Linux main entry needs:
 * lv_init() and lv_main_loop(). It brings up crypto + identity, seeds
 * the RNG, and runs the tick loop. No theater, no Windows-only phases.
 */
#ifndef _WIN32

#include "leviathan.h"
#include "platform.h"

#include <stdio.h>

static u64 s_boot_ns = 0;
static int s_inited = 0;

void lv_init(void) {
    if (s_inited) return;
    lv_plat_init();

    memset(&g_state, 0, sizeof g_state);
    g_state.magic      = LV_MAGIC;
    g_state.boot_time   = lv_plat_now_ms();
    g_state.mode        = (OpMode)0;   /* PASSIVE until a beacon escalates */
    g_state.threat_level = 0.0f;
    g_state.opsec_level  = 1.0f;

    /* crypto + identity */
    lv_crypto_init();

    /* node id from RNG */
    lv_plat_random(g_state.node_id_bytes, sizeof g_state.node_id_bytes);
    g_state.node_id = g_state.node_id_bytes[0]
                    | (g_state.node_id_bytes[1] << 8)
                    | (g_state.node_id_bytes[2] << 16)
                    | (g_state.node_id_bytes[3] << 24);

    s_boot_ns = lv_plat_now_ns();
    s_inited = 1;
}

void lv_main_loop(void) {
    if (!s_inited) lv_init();

    g_state.tick_count++;

    /* Honest minimal tick: update threat-blend and last_beacon timestamp.
       The full beacon/C2/role dispatch wiring lands when the network and
       role subsystems are rebuilt (see README status table). */
    g_state.last_beacon = lv_plat_now_ms();

    /* light opsec blend: keep opsec_level = 1 - threat_level */
    g_state.opsec_level = 1.0f - g_state.threat_level;
}

#endif /* _WIN32 */
