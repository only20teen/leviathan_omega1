/*
 * LEVIATHAN — NECROMANCER (Tier 13, Special)
 * Dead-peer revival. Scans the peer list for peers whose last_seen
 * has gone silent for more than 1 hour but the reliability score is
 * still > 0.4, and emits a "revive" packet via stego so peer swarms
 * can attempt re-establishment before eviction.
 *
 * Recovery is shallow — if the peer really is dead, the devourer
 * will eventually reclaim its slot; this role just buys the swarm a
 * final liveness probe.
 */

#include "../include/roles.h"
#include "../include/platform.h"

void lv_role_necromancer(void) {
    u64 now = lv_plat_now_ms();

    u8 note[64];
    u32 p = 0;
    *(u32 *)(note + p) = 0x4E454352;       /* "NECR" */
    p += 4;
    *(u32 *)(note + p) = g_state.node_id;
    p += 4;

    u32 considered = 0;
    for (u32 i = 0; i < g_state.peer_count && i < LV_MAX_PEERS && p + 16 < sizeof(note); i++) {
        Peer *p_ = &g_state.peers[i];
        if (p_->reliability < 0.4f) continue;
        if (p_->last_seen > now - 3600000) continue;     /* still active */

        considered++;
        /* Pack the peer ID + last_seen into the note. */
        memcpy(note + p, p_->id, 4);
        p += 4;
        *(u64 *)(note + p) = p_->last_seen;
        p += 8;
    }

    if (considered == 0) return;

    int chan = (int)((now / 60000) % 6);
    lv_stego_send(note, p, chan);
}
