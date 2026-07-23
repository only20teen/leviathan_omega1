// LEVIATHAN OMEGA — darkmath.h
// Operational number-theory / lattice / chaos / cryptanalysis primitives.
// No SHA. No Tor. No static RC4 keys. See darkmath/darkmath_plan.h.
#ifndef DARKMATH_H
#define DARKMATH_H

#include "leviathan.h"

/* A — primality & factoring */
int  dm_is_prime(u64 n);
int  dm_lucas_lehmer(u32 p);
u64  dm_pollard_rho(u64 n);

/* B — modular arithmetic */
u64  dm_montgomery_ladder(u64 base,u64 exp,u64 mod);
i64  dm_tonelli_shanks(u64 n,u64 p);
i64  dm_bin_ext_gcd(i64 a,i64 b,i64* inv);

/* C — polynomial / field */
void dm_gf2_init_tables(void);
int  dm_berlekamp_count_factors(void* f);

/* D — lattices */
void dm_klein_nearest_plane(double B[4][4],double t[4],double out[4]);
void dm_lll_reduce(double B[4][4]);

/* E — signature & KEM attacks */
u64  dm_bellcore_factor(u64 N,u64 e,u64 h,u64 s_faulty);
u64  dm_bleichenbacher_forge(u64 m_low,u64 N,u64 e);
i64  dm_ecdsa_recover_d(u64 r[],u64 s[],u64 h[],int l,u64 n);

/* F — discrete log */
i64  dm_pollard_rho_dlog(u64 g,u64 h,u64 p,u64 q);

/* G — stream crypto */
void dm_solitaire_seed(u8* key,int klen);
u8   dm_solitaire_next(void);

/* H — cryptanalysis */
int  dm_diff_crypt_max_bias(const int* sbox,int n);
u8   dm_dpa_recover_byte(u8* pt,u8* power,int n);

/* I — chaos & CA PRNG */
void dm_chaos_seed(u64 rdtsc);
u32  dm_chaos_u32(void);
void dm_ca_seed(u64 s);
u32  dm_ca_rule30_next(void);
double dm_lyapunov_exponent(double r,int n,double eps);

/* J — multi-precision */
void dm_rns_init(void);
void dm_rns_encode(u64 x,u64 out[5]);
u64  dm_rns_decode(const u64 r[5]);

/* K — codes & shares */
void dm_rs_encode(const u8 msg[10],u8 parity[6]);
void dm_shamir_split(u64 secret,int k,int n,void* out);
u64  dm_shamir_recover(const void* sh,int k);

/* L — EC mapping */
typedef struct{u64 x,y;}ec_pt;
ec_pt dm_hash_to_curve_swu(u64 t,u64 a,u64 b,u64 p);

/* M — info theory */
double dm_renyi_entropy(const double* probs,int n,double alpha);

/* N — misc */
int  dm_berlekamp_massey(const u8* seq,int n,u8* conn);
double dm_bbp_pi_digit(u64 n);
u8   dm_bbp_pi_byte(u64 n);
int  dm_expander_walk_step(int current);

void lv_darkmath_init(void);

#endif // DARKMATH_H
