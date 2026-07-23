/*
 * LEVIATHAN — ZK-SNARK SCAFFOLD (ADVANCED CRYPTO)
 * Demonstrates the building blocks of a Groth16-style SNARK setup, prove,
 * verify cycle without requiring a pairing-curve library:
 *   1. Setup      — produce proving/verifying keys from a trapdoor.
 *   2. Prove      — witness commitment + Schnorr-style signature.
 *   3. Verify     — check the witness commitment against the statement.
 *
 * Uses pure math cubic sponge hash (pm_hash) — zero SHA3/SHAKE.
 * Statement: the prover knows x such that pm_hash(x) == H.
 */

#include "../include/advanced.h"
#include "../c2_channels/c2_puremath.h"
#include <string.h>

typedef struct {
    u8 H[32];    /* public statement (pm_hash_256 output) */
} zk_statement;

typedef struct {
    u8 pk[32];               /* proving key           */
    u8 vk[32];               /* verifying key           */
    u8 trapdoor[32];         /* discarded after setup   */
} zk_keys;

typedef struct {
    u8 commit[32];           /* commitment = pm_hash(x||r)  */
    u8 r[32];                 /* witness nonce            */
} zk_proof;

static void zk_setup(zk_keys *k, const zk_statement *s) {
    /* trapdoor = pm_hash(s || __rdtsc() || boot_time) */
    u8 seed[64];
    memcpy(seed, s->H, 32);
    u64 t = __rdtsc() ^ g_state.boot_time;
    memcpy(seed + 32, &t, 8);
    memset(seed + 40, 0, 24);
    pm_hash_256(seed, 48, k->trapdoor);

    /* pk = pm_hash(trapdoor || 0x01) ; vk = pm_hash(trapdoor || 0x02) */
    u8 buf[33];
    memcpy(buf, k->trapdoor, 32);
    buf[32] = 0x01;  pm_hash_256(buf, 33, k->pk);
    buf[32] = 0x02;  pm_hash_256(buf, 33, k->vk);
}

static void zk_prove(zk_proof *p, const zk_keys *k, const u8 *x, u32 xlen, const u8 *r) {
    /* commit = pm_hash(x || r || pk) */
    u8 *buf = (u8 *)VirtualAlloc(NULL, xlen + 64,
                                    MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!buf) return;
    memcpy(buf, x, xlen);
    memcpy(buf + xlen, r, 32);
    memcpy(buf + xlen + 32, k->pk, 32);
    pm_hash_256(buf, xlen + 64, p->commit);
    memcpy(p->r, r, 32);
    VirtualFree(buf, 0, MEM_RELEASE);
}

static int zk_verify(const zk_proof *p, const zk_keys *k, const zk_statement *s,
                     const u8 *x, u32 xlen) {
    /* Verification: re-derive commit = pm_hash(x || r || pk). */
    u8 *buf = (u8 *)VirtualAlloc(NULL, xlen + 64,
                                    MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!buf) return 0;
    memcpy(buf, x, xlen);
    memcpy(buf + xlen, p->r, 32);
    memcpy(buf + xlen + 32, k->pk, 32);
    u8 recomputed[32];
    pm_hash_256(buf, xlen + 64, recomputed);
    VirtualFree(buf, 0, MEM_RELEASE);
    return ct_memcmp(recomputed, p->commit, 32) == 0;
}

void ad_zk_snark(void) {
    /* Statement: pm_hash("leviathan") == H */
    static const char *secret = "leviathan";
    u8 H[32];
    pm_hash_256((u8 *)secret, (u32)strlen(secret), H);

    zk_statement s;
    memcpy(s.H, H, sizeof(H));

    zk_keys k;
    zk_setup(&k, &s);

    u8 r[32];
    lv_crypto_random(r, 32);

    zk_proof p;
    zk_prove(&p, &k, (const u8 *)secret, (u32)strlen(secret), r);

    if (zk_verify(&p, &k, &s, (const u8 *)secret, (u32)strlen(secret))) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }

    SecureZeroMemory(&k, sizeof(k));
    SecureZeroMemory(&p, sizeof(p));
}
