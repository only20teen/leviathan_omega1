#include "../include/leviathan.h"
#include "darkmath_plan.h"
/* darkmath main — exposes lv_darkmath_init() that self-tests every primitive */
extern void dm_miller_rabin_test(void);
extern void dm_lucas_lehmer_test(void);
extern void dm_pollard_rho_factor_test(void);
extern void dm_montgomery_ladder_test(void);
extern void dm_tonelli_shanks_test(void);
extern void dm_bin_ext_euclid_test(void);
extern void dm_crt_interp_test(void);
extern void dm_poly_ring_test(void);
extern void dm_gf2_8_test(void);
extern void dm_lagrange_interp_test(void);
extern void dm_berlekamp_factor_test(void);
extern void dm_klein_lattice_test(void);
extern void dm_lll_test(void);
extern void dm_ntru_lwe_test(void);
extern void dm_ecdsa_nonce_recover_test(void);
extern void dm_bellcore_test(void);
extern void dm_bleichenbacher_test(void);
extern void dm_schnorr_test(void);
extern void dm_pedersen_test(void);
extern void dm_dual_ec_test(void);
extern void dm_pollard_rho_dlog_test(void);
extern void dm_solitaire_test(void);
extern void dm_rc4_fms_test(void);
extern void dm_linear_crypt_test(void);
extern void dm_diff_crypt_test(void);
extern void dm_hamming_dpa_test(void);
extern void dm_chaos_logistic_test(void);
extern void dm_ca_rule30_test(void);
extern void dm_lyapunov_test(void);
extern void dm_karatsuba_test(void);
extern void dm_rns_test(void);
extern void dm_reed_solomon_test(void);
extern void dm_shamir_share_test(void);
extern void dm_hash_to_curve_test(void);
extern void dm_renyi_entropy_test(void);
extern void dm_berlekamp_massey_test(void);
extern void dm_bbp_pi_test(void);
extern void dm_spectral_expander_test(void);
extern void dm_lattice_collisions_test(void);
extern void dm_pell_test(void);
void lv_darkmath_init(void){
 dm_miller_rabin_test();dm_lucas_lehmer_test();dm_pollard_rho_factor_test();
 dm_montgomery_ladder_test();dm_tonelli_shanks_test();dm_bin_ext_euclid_test();
 dm_crt_interp_test();dm_poly_ring_test();dm_gf2_8_test();dm_lagrange_interp_test();
 dm_berlekamp_factor_test();dm_klein_lattice_test();dm_lll_test();dm_ntru_lwe_test();
 dm_ecdsa_nonce_recover_test();dm_bellcore_test();dm_bleichenbacher_test();
 dm_schnorr_test();dm_pedersen_test();dm_dual_ec_test();
 dm_pollard_rho_dlog_test();dm_solitaire_test();dm_rc4_fms_test();
 dm_linear_crypt_test();dm_diff_crypt_test();dm_hamming_dpa_test();
 dm_chaos_logistic_test();dm_ca_rule30_test();dm_lyapunov_test();
 dm_karatsuba_test();dm_rns_test();dm_reed_solomon_test();dm_shamir_share_test();
 dm_hash_to_curve_test();dm_renyi_entropy_test();dm_berlekamp_massey_test();
 dm_bbp_pi_test();dm_spectral_expander_test();dm_lattice_collisions_test();
 dm_pell_test();
}
