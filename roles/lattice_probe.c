/*
 * LEVIATHAN — LATTICE PROBE (Tier 12, Quantum/Exotic)
 * Probes for hilariously-bad lattice-crypto implementations by feeding
 * a few well-known malformed lattice vectors through the harness's
 * ML-KEM API (via lv_c2_send) and measuring the response distribution.
 * If the encap-decap round-trip succeeds on a malformed ciphertext,
 * the host's Kyber implementation is buggy and the operator can drop a
 * classical-decrypt adapter around it.
 */

#include "../include/roles.h"

static const u8 g_malformed_ct[KYBER_CIPHERTEXTBYTES] = { 0 };

void lv_role_lattice_probe(void) {
    u8 pk[KYBER_PUBLICKEYBYTES] = { 0 };
    u8 sk[KYBER_SECRETKEYBYTES] = { 0 };
    kyber1024_keygen(pk, sk);
    u8 ss_decaps[SHA3_256_BYTES] = { 0 };

    /* Attempt to decap a malformed CT (all zeros). A correct Kyber
     * implementation will return a pseudorandom "implicit rejection"
     * secret; a buggy one may return 0 or a deterministic value. */
    kyber1024_decaps(ss_decaps, g_malformed_ct, sk);

    /* Hash the decapsulation result so the operator can compare it
     * against the expected implicit-rejection output for this key. */
    u8 probe[1 + SHA3_256_BYTES];
    u32 p = 0;
    probe[p++] = (u8)0xAA;
    sha3_256(ss_decaps, sizeof(ss_decaps), probe + p);
    p += SHA3_256_BYTES;

    /* Wrap a header around the digest. */
    u8 digest[40];
    *(u32 *)(digest)    = 0x4C505231;       /* "LPR1" */
    *(u32 *)(digest + 4) = g_state.node_id;
    memcpy(digest + 8, probe + 1, 32);

    lv_c2_send(digest, sizeof(digest));
}
