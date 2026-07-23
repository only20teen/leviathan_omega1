/*
 * LEVIATHAN — CRITIC (Tier 2, Defense)
 * Audits other roles for failure symptoms. Reads g_state signals to
 * infer whether key subsystems have died:
 *   - Flat beacons despite uptime > 10 min ⇒ c2/echo death → net_init.
 *   - Infection count zero for 30 min        ⇒ devourer death.
 *   - AI confidence has gone negative       ⇒ thinker failure → re-init AI.
 *
 * The critic is intentionally lazy and idempotent: it only kicks in
 * after at least one minute of data has been collected.
 */

#include "../include/roles.h"

void lv_role_critic(void) {
    u64 now = GetTickCount64();
    u64 uptime = now - g_state.boot_time;
    if (uptime < 60000) return;

    if (g_state.beacon_count == 0 && uptime > 10 * 60 * 1000) {
        lv_persist_all();
        lv_net_init();
    }

    static u64 last_devour_kick;
    if (g_state.infection_count == 0 &&
        now - last_devour_kick > 30 * 60 * 1000) {
        lv_devourer_init();
        last_devour_kick = now;
    }

    if (g_state.ai_confidence < 0.0f) {
        lv_ai_init();
    }

    lv_ai_self_heal_check();
}
