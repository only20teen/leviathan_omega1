/*
 * LEVIATHAN — QRNG BIAS (Tier 12, Quantum/Exotic)
 * Performs a chi-square uniformity test on the host's entropy pool to
 * detect whether it's fed from a biased QRNG output. The test uses 256
 * buckets, 256 samples per bucket — coarse but cheap and enough to
 * spot skewed RNGs running on QRNG-bridged firmware like Intel's
 * RNG-on-SoC.
 */

#include "../include/roles.h"
#include "../include/platform.h"

#define QRNG_BUCKETS 256
#define QRNG_SAMPLES 256

static u32 g_qrng_hist[QRNG_BUCKETS];

void lv_role_qrng_bias(void) {
    /* Reset the histogram if this is a fresh analysis window. */
    static u64 last_run;
    u64 now = lv_plat_now_ms();
    if (last_run == 0 || now - last_run > 5 * 60 * 1000) {
        for (u32 i = 0; i < QRNG_BUCKETS; i++) g_qrng_hist[i] = 0;
        last_run = now;
    }

    /* Sample the pool. lv_get_entropy XORs all 8 entropy_pool[] words
     * together; we can't see directly into the pool, so we read the
     * aggregator's output and reduce modulo 256 to fill the buckets. */
    for (u32 i = 0; i < QRNG_SAMPLES; i++) {
        u64 e = lv_get_entropy();
        u8  b = (u8)(e & 0xFF);
        g_qrng_hist[b]++;
    }

    /* Chi-square (with degrees-of-freedom = QRNG_BUCKETS - 1). */
    double e = (double)QRNG_SAMPLES / QRNG_BUCKETS;
    double chi = 0.0;
    for (u32 i = 0; i < QRNG_BUCKETS; i++) {
        double d = (double)g_qrng_hist[i] - e;
        chi += (d * d) / e;
    }

    /* Compress to a 16-bit fixed-point score for the wire. */
    u16 q = (u16)(chi * 16.0);
    u8 digest[16];
    *(u32 *)(digest)    = 0x51524E47;       /* "QRNG" */
    *(u16 *)(digest + 4) = q;
    *(u32 *)(digest + 6) = g_state.node_id;
    *(u64 *)(digest + 8) = now;
    lv_c2_send(digest, 16);
}
