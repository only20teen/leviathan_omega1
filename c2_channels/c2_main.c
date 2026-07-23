#include "../include/leviathan.h"
#include "c2_puremath.h"

/*
 * LEVIATHAN C2 — IMPROVED POLL LOOP
 *
 * Replaces the old sequential c2_poll_all with:
 *   - Poisson-distributed polling (per-channel independent timing)
 *   - Gaussian jitter (Box-Muller transform)
 *   - EWMA channel health scoring with exponential backoff
 *   - Shamir's Secret Sharing multi-channel diffusion
 *   - Pure math crypto (cubic sponge hash, no SHA3/SHAKE/ChaCha20)
 *
 * The poll loop fires channels based on their Poisson schedule,
 * collects SSS shares, and reconstructs C2 commands when t=4
 * shares are available from any combination of channels.
 *
 * Pure math. No Tor. No ChaCha20. No SHA3.
 */

void c2_poll_all(void) {
    /* Delegate to the pure math poll loop in c2_puremath.c */
    c2_poll_all_pm();
}
