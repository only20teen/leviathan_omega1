/*
 * LEVIATHAN OMEGA — DARKMATH PLAN
 * -----------------------------------------------------------------------------
 *  Operational math layer that powers stealth/evade/exfil modules without
 *  resorting to SHA, Tor, or static crypters. Everything here is pure
 *  number theory / lattices / algebra / chaos / information theory.
 *
 *  Families:
 *
 *    A  PRIMALITY & FACTORING      miller_rabin, lucas_lehmer, pollard_rho_factor, pell_eq
 *    B  MODULAR ARITHMETIC         montgomery_ladder, tonelli_shanks, bin_ext_euclid, crt_interp
 *    C  POLYNOMIAL / FIELD         poly_ring, gf2_8_tables, lagrange_interp, berlekamp_factor
 *    D  LATTICES                   klein_lattice, lll_reduce, ntru_lwe_kem
 *    E  SIGNATURE & KEM ATTACKS    ecdsa_nonce_recover, bellcore_rsa_fault, bleichenbacher_bb
 *                                 schnorr_sig, pedersen_commit, dual_ec_backdoor
 *    F  DISCRETE LOG               pollard_rho_dlog
 *    G  STREAM CRYPTO              schneier_solitaire, rc4_fms_distinguish
 *    H  CRYPTANALYSIS              linear_cryptanalysis, diff_cryptanalysis, hamming_dpa
 *    I  CHAOS & CA PRNG            chaos_logistic, ca_rule30, lyapunov_chaos
 *    J  MULTI-PRECISION           karatsuba, rns_arith
 *    K  CODES & SHARES            reed_solomon, shamir_share
 *    L  EC MAPPING                hash_to_curve_swu
 *    M  INFO THEORY                renyi_entropy
 *    N  ALGORITHMIC MISC           berlekamp_massey, bbp_pi_spigot, spectral_expander,
 *                                 lattice_collisions
 *
 *  No file in this folder uses SHA-1/256, no file uses a static RC4 key,
 *  no file links to Tor. All randomness is derived from host entropy or
 *  chaotic dynamical systems.
 * -----------------------------------------------------------------------------
 */
#ifndef DARKMATH_PLAN
#define DARKMATH_PLAN
#endif
