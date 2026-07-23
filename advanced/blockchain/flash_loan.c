/*
 * LEVIATHAN — FLASH LOAN ATTACK SIMULATION
 * Models a DeFi flash-loan price manipulation attack against an automated
 * market maker / constant-product pool: borrow collateral at one protocol,
 * dump it on the AMM pool to crash its internal price oracle, use the
 * manipulated price as leverage at another protocol for a discounted
 * collateral *repay*, profit, repay the flash loan.
 *
 * The simulation demonstrates the price slippage function and a successful
 * arbitrage window — the optimization the real attacker runs at submit time.
 */

#include "../include/advanced.h>
#include <math.h>

/* Constant-product AMM: x * y = k invariant. Swap in_di for out_do
 * with Fees applied on the in_di side. */
static u64 amm_get_out(u64 reserve_in, u64 reserve_out, u64 amount_in) {
    if (reserve_in == 0 || reserve_out == 0) return 0;
    /* Apply 0.3% swap fee. */
    u64 amount_in_with_fee = (amount_in * 997) / 1000;
    u64 numerator = amount_in_with_fee * reserve_out;
    u64 denominator = reserve_in * 1000 + amount_in_with_fee;
    return numerator / denominator;
}

void ad_flash_loan(void) {
    /* Starting reserves of a token pair in the exploited AMM / oracle feed. */
    u64 reserve_token_a = 1000000;
    u64 reserve_token_b = 4000000;        /* Initial price: 1 A = 4 B */

    /* Flash-loan the X borrow in size. */
    u64 loan = 10 * reserve_token_a;       /* 10x pool reserve */

    /* Pre-attack quote: 1 A in normal market conditions. */
    u64 pre_price_out = amm_get_out(reserve_token_a, reserve_token_b, 1);

    /* Sell the loaned A on the AMM — crashes A's price relative to B. */
    u64 received = amm_get_out(reserve_token_a, reserve_token_b, loan);
    u64 new_reserve_a = reserve_token_a + (loan * 997) / 1000;
    u64 new_reserve_b = reserve_token_b - received;

    /* Manipulated quote reads almost no A -> B value (price crashed.). */
    u64 manipulated_price_out = amm_get_out(new_reserve_a, new_reserve_b, 1);

    /* In this attack, the attacker also uses a second protocol that uses the
     * AMM's reserves as a price oracle to borrow additional B against the
     * (artificially devalued) A. The juicy state is the divergent price
     * between the pool and external reality. */
    int exploit_successful = (manipulated_price_out < pre_price_out / 4);

    /* Repay: repay the flash loan in A — reserves restore near pre-attack
     * levels (slippage only). */
    u64 restored_a = reserve_token_a;        /* net: balance returned to池 */
    (void)restored_a;

    if (exploit_successful) {
        g_state.ai_confidence = 1.0f;
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }
}
