/*
 * LEVIATHAN — STRATEGIST (Tier 1, Command)
 * Game-theoretic adversary model. Samples threat_level into a rolling
 * buffer, derives the EMA slope, and if the trend is rising fast,
 * pre-emptively flips the swarm into MODE_STEALTH before overmind's
 * smoothed signal would have triggered it.
 *
 * Samples at most once per minute; needs STRAT_HISTORY samples before
 * emitting predictions.
 */

#include "../include/roles.h"
#include "../include/platform.h"

#define STRAT_HISTORY  16

static float g_strat_hist[STRAT_HISTORY];
static u32   g_strat_idx;
static u64   g_strat_last_update;

void lv_role_strategist(void) {
    u64 now = lv_plat_now_ms();
    if (now - g_strat_last_update < 60000) return;
    g_strat_last_update = now;

    g_strat_hist[g_strat_idx] = g_state.threat_level;
    g_strat_idx = (g_strat_idx + 1) % STRAT_HISTORY;

    float prev = 0.0f, cur = 0.0f;
    u32  counted = 0;
    for (u32 i = 0; i < STRAT_HISTORY; i++) {
        u32 slot = (g_strat_idx + i) % STRAT_HISTORY;
        float v  = g_strat_hist[slot];
        if (i < STRAT_HISTORY / 2) prev += v;
        else                      cur  += v;
        if (v > 0.0f) counted++;
    }
    if (counted < STRAT_HISTORY) return;

    float delta = (cur - prev) / ((float)STRAT_HISTORY / 2.0f);

    if (delta > 0.10f && g_state.threat_level > 0.3f &&
        g_state.mode == MODE_ACTIVE) {
        g_state.mode = MODE_STEALTH;
    }

    if (g_state.threat_level > 0.6f) {
        lv_evade_callstack_spoof(NULL);
    }
}
