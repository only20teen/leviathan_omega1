/*
 * LEVIATHAN — SMART CONTRACT ATTACK SIMULATION
 * Detects / demonstrates two canonical smart-contract vulnerabilities:
 *   1. Reentrancy       — withdraw() calls back into itself before balance is updated.
 *   2. Integer overflow — unchecked arithmetic wraps balance to UINT256_MAX + 1.
 *
 * We host a minimal EVM-like runtime with the relevant opcodes -> no real
 * EVM is needed. The output primes lv_ai_anomaly_check with exploitation
 * success flags.
 */

#include "../include/advanced.h"
#include <string.h>

typedef struct {
    u64 balance;
    u64 opaque;     /* reserved for future 256-bit balance extension */
} sc_account;

#define LV_U256_MAX 0xFFFFFFFFFFFFFFFFULL

typedef struct {
    sc_account attacker;
    sc_account victim;
    int        reentrant;
    int        overflow;
    int        recursion_depth;
} sc_simulation;

/* Vulnerable withdraw() — updates balance AFTER the external call. */
static void sc_vulnerable_withdraw(sc_simulation *s) {
    if (s->victim.balance < 10) return;
    /* External call placeholder */
    s->recursion_depth++;
    if (!s->reentrant && s->recursion_depth < 5) {
        /* Attacker's fallback re-invokes withdraw. */
        s->reentrant = 1;
        sc_vulnerable_withdraw(s);
    }
    s->victim.balance -= 10;
    s->attacker.balance += 10;
}

static void sc_vulnerable_deposit(sc_simulation *s, u64 amount) {
    /* Unchecked arithmetic — overflow attack. */
    s->victim.balance += amount;
    if (s->victim.balance < amount) {
        s->overflow = 1;
    }
}

void ad_smart_contract(void) {
    sc_simulation s = {0};
    s.attacker.balance = 0;
    s.victim.balance   = 100;

    sc_vulnerable_withdraw(&s);
    /* At this point the attacker might have drained more than the victim
     * could legitimately pay. */
    if (s.attacker.balance > 10) {
        g_state.ai_confidence = 1.0f;     /* reentrancy succeeded */
    }

    /* Integer overflow. */
    sc_simulation s2 = {0};
    s2.victim.balance = LV_U256_MAX - 5;
    sc_vulnerable_deposit(&s2, 100);
    if (s2.overflow) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
        /* Overflow got us a massive balance. The Full EVM returns the
         * modular reduction. */
    }
}
