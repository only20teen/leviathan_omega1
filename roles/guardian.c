/*
 * LEVIATHAN — GUARDIAN (Tier 2, Defense)
 * Byzantine peer defense. Decays peer reliability over time, downranks
 * jittery (high-latency) peers, and broadcasts a quarantine packet when
 * reliability collapses below 30% so swarm nodes stop routing through
 * the bad peer.
 *
 * Also runs the advanced anti-reversing checks (ad_integrity_check +
 * ad_breakpoint_detect) once per minute. When threat is genuinely low,
 * opportunistically triggers self-heal.
 */

#include "../include/roles.h"
#include "../include/platform.h"

extern void ad_integrity_check(void);
extern void ad_breakpoint_detect(void);

void lv_role_guardian(void) {
    static u64 last_hard_check;
    u64 now = lv_plat_now_ms();
    if (now - last_hard_check > 60000) {
        ad_integrity_check();
        ad_breakpoint_detect();
        last_hard_check = now;
    }

    for (u32 i = 0; i < g_state.peer_count && i < LV_MAX_PEERS; i++) {
        Peer *p = &g_state.peers[i];

        if (p->last_seen < now - 3600000)  p->reliability *= 0.9f;
        if (p->latency_ms > 4000)          p->reliability *= 0.8f;

        if (p->reliability < 0.3f) {
            u8 quarantine[5] = { 0x10 };
            memcpy(quarantine + 1, p->id, 4);
            lv_c2_send(quarantine, sizeof(quarantine));
        }
    }

    if (g_state.threat_level < 0.2f) {
        lv_ai_self_heal_check();
    }
}
