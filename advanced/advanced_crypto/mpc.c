/*
 * LEVIATHAN — MULTI-PARTY COMPUTATION (MPC) SCAFFOLD
 * Implements Shamir's (t, n) secret-sharing with modular arithmetic over
 * a 256-bit prime field — useful for distributing beacon secrets across
 * swarm peers such that no single node can reconstruct them alone.
 *
 * Reconstruct at t+1 shares via Lagrange interpolation modulo p.
 */

#include "../include/advanced.h"
#include <string.h>

#define LV_MPC_SHARES  5
#define LV_MPC_THOLD   3
#define LV_MPC_BITS    32          /* use a 32-bit prime for demo */

/* A small prime > 2^31 keeps arithmetic portable without a bigint library. */
#define LV_MPC_P       0xFFFFFFFBu

typedef struct {
    u32 x;
    u32 y;
} mpc_share;

static u32 mod_inv(u32 a) {
    /* Fermat: a^(p-2) mod p  for p prime */
    u32 result = 1, base = a % LV_MPC_P, exp = LV_MPC_P - 2;
    while (exp) {
        if (exp & 1) result = (u32)(((u64)result * base) % LV_MPC_P);
        base = (u32)(((u64)base * base) % LV_MPC_P);
        exp >>= 1;
    }
    return result;
}

static void mpc_split(u32 secret, mpc_share out[LV_MPC_SHARES]) {
    /* Polynomial: f(x) = secret + a1 x + a2 x^2 (mod p) — t=2 means degree-2. */
    u32 a1 = (u32)(__rdtsc() % LV_MPC_P);
    u32 a2 = (u32)(__rdtsc() % LV_MPC_P);

    for (u32 i = 0; i < LV_MPC_SHARES; i++) {
        u32 x = i + 1;         /* x = 0 would leak the secret */
        u64 fx = secret;
        fx = (fx + (u64)a1 * x)            % LV_MPC_P;
        fx = (fx + (u64)a2 * x * x)        % LV_MPC_P;
        out[i].x = x;
        out[i].y = (u32)fx;
    }
}

static u32 mpc_reconstruct(const mpc_share *sh, u32 cnt) {
    /* Lagrange interpolation at x = 0 over GF(p). */
    u32 result = 0;
    for (u32 i = 0; i < cnt; i++) {
        u32 xi = sh[i].x, yi = sh[i].y;
        u64 lagr = 1;
        for (u32 j = 0; j < cnt; j++) {
            if (i == j) continue;
            /* lagr *= (0 - xj) / (xi - xj)  (mod p) */
            u32 num = (LV_MPC_P - sh[j].x) % LV_MPC_P;
            u32 den = (xi + LV_MPC_P - sh[j].x) % LV_MPC_P;
            lagr = (lagr * num) % LV_MPC_P;
            lagr = (lagr * mod_inv(den)) % LV_MPC_P;
        }
        result = (u32)((result + (u64)yi * lagr) % LV_MPC_P);
    }
    return result;
}

void ad_mpc(void) {
    u32 secret = (u32)(__rdtsc() % LV_MPC_P);
    mpc_share shares[LV_MPC_SHARES];
    mpc_split(secret, shares);

    /* Reconstruct from the threshold subset. */
    mpc_share subset[LV_MPC_THOLD];
    for (u32 i = 0; i < LV_MPC_THOLD; i++) subset[i] = shares[i];
    u32 recovered = mpc_reconstruct(subset, LV_MPC_THOLD);

    if (recovered == secret) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }
    SecureZeroMemory(shares, sizeof(shares));
    SecureZeroMemory(subset, sizeof(subset));
}
