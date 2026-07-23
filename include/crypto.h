/*
 * LEVIATHAN — POST-QUANTUM CRYPTO HEADER
 * Kyber-1024 (FIPS 203) + Dilithium-5 (FIPS 204) + SPHINCS+ (FIPS 205)
 */

#ifndef CRYPTO_H
#define CRYPTO_H

#include "leviathan.h"

/* ═══════ KYBER-1024 (NIST FIPS 203, Category 5) ═══════ */
#define KYBER_N             256
#define KYBER_Q             3329
#define KYBER_K             4
#define KYBER_ETA1          2
#define KYBER_ETA2          2
#define KYBER_DU            10
#define KYBER_DV            4

/* ═══════ DILITHIUM-5 (NIST FIPS 204, Category 5) ═══════ */
#define DILITHIUM_N         256
#define DILITHIUM_Q         8380417
#define DILITHIUM_ETA       2
#define DILITHIUM_TAU       60
#define DILITHIUM_BETA      120
#define DILITHIUM_GAMMA1    (1 << 19)
#define DILITHIUM_GAMMA2    ((DILITHIUM_Q - 1) / 88)

/* ═══════ SPHINCS+ (NIST FIPS 205, SHAKE-256s) ═══════ */
#define SPHINCS_N           32
#define SPHINCS_H           68
#define SPHINCS_D           17
#define SPHINCS_A           9
#define SPHINCS_K           35
#define SPHINCS_W           16

/* ═══════ NTT PARAMETERS ═══════ */
#define NTT_N               256
#define NTT_Q               3329
#define NTT_ROOT            17

/* ═══════ CRYPTO API (see crypto.c for implementation) ═══════ */

#endif /* CRYPTO_H */
