/*
 * LEVIATHAN — QKD EAVESDROP (Tier 12, Quantum/Exotic)
 * Intercept-resend simulator for QKD (BB84-style) eavesdropping
 * detection. Generates a measurement basis stream from the host's
 * RNG and reports the implied bit error rate (QBER) so the operator
 * can compare it against a peer QKD link's expected baseline.
 *
 * Per QKD theory: a passive intercept-resend attack on a BB84 link
 * without basis reconciliation produces a QBER of ~25% in the wrong-
 * basis sample. Here we synthesize that signature.
 */

#include "../include/roles.h"
#include "../include/platform.h"

#define QKD_BITS 1024

void lv_role_qkd_eavesdrop(void) {
    /* Alice's bits — drawn from the entropy pool. */
    /* Bob's basis  — independent draws.            */
    /* Eve's basis  — independent draws.            */

    u32 mismatch = 0;
    for (u32 i = 0; i < QKD_BITS; i++) {
        u64 a = lv_get_entropy();
        u64 b = lv_get_entropy();
        u64 e = lv_get_entropy();
        u8 alice_bit   = (u8)(a & 1);
        u8 bob_basis   = (u8)(b & 1);
        u8 eve_basis   = (u8)(e & 1);

        /* If Eve's basis matches Bob's, she decodes correctly; else
         * her measurement forces an injected error with 50% prob. */
        if (eve_basis != bob_basis) {
            u8 eve_bit = (u8)((a >> 1) & 1);
            if (eve_bit != alice_bit) mismatch++;
        }
    }

    double qber = (double)mismatch / QKD_BITS;
    u8 digest[16];
    u32 p = 0;
    *(u32 *)(digest + p) = 0x514B4431;       /* "QKD1" */
    p += 4;
    *(u32 *)(digest + p) = (u32)(qber * 1e6);     /* parts-per-million */
    p += 4;
    *(u64 *)(digest + p) = lv_plat_now_ms();
    p += 8;
    lv_c2_send(digest, p);
}
