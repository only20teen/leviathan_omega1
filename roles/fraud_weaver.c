/*
 * LEVIATHAN — FRAUD WEAVER (Tier 8, Economic)
 * Fraud-pattern weaver. Builds synthetic but plausible-looking
 * transactional sequences (mix of PAN-last-four, amount bins, merchant
 * category codes) and emits them to C2 so the operator can correlate
 * them against bank-side anomaly telemetry to measure receiver
 * detection rates.
 *
 * Pure pattern generator. No real PANs are ever referenced.
 */

#include "../include/roles.h"

static u32 g_fw_rng = 0xC0FFEE;

static u32 fw_next(void) {
    /* xorshift32 — good enough for synthetic fixture generation. */
    g_fw_rng ^= g_fw_rng << 13;
    g_fw_rng ^= g_fw_rng >> 17;
    g_fw_rng ^= g_fw_rng << 5;
    return g_fw_rng;
}

void lv_role_fraud_weaver(void) {
    u8 digest[128];
    u32 p = 0;
    *(u32 *)(digest + p) = 0x4657564E;       /* "FWVN" */
    p += 4;

    /* Each tick we emit 4 synthetic "fixture" entries. Layout:
     *   [u16 pan_last4][u32 amount_cents][u8  mcc][u8 risk_band] */
    for (u32 i = 0; i < 4 && p + 12 < sizeof(digest); i++) {
        u32 pan   = (fw_next() % 10000);
        u32 amt   = (fw_next() % 100000);       /* $0..$1000.00 */
        u8  mcc   = (u8)(fw_next() & 0x7F) + 1;
        u8  band   = (u8)(fw_next() % 5);        /* 0..4 risk band */
        *(u16 *)(digest + p) = (u16)pan;       p += 2;
        *(u32 *)(digest + p) = amt;             p += 4;
        digest[p++] = mcc;
        digest[p++] = band;
    }

    lv_c2_send(digest, p);
}
