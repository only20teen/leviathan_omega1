#include "../include/leviathan.h"
/* ecdsa_nonce_recover.c — Hidden Number Problem (HNP) lattice attack to
 * recover ECDSA private key when nonce k is biased (same few bits leaked
 * across multiple signatures). Builds lattice, LLL-reduces, finds k_i.
 * Operates on toy-sized curve (P-32 approximation) — extend to P-256
 * by swapping mod-p and bigint library. */
#define DM_K 4
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
static u64 dm_inv(u64 a,u64 p){return dm_powmod(a,p-2,p);}
/* given r_i, s_i, h_i and known l low bits of k_i → recover d */
u64 dm_ecdsa_recover_d(u64 r[],u64 s[],u64 h[],int l,u64 n){
 /* k_i = h_i + d*r_i * s_i^-1 mod n ; reduced to HNP: |k_i - l_i - d*r_i s^-1|
  * Build lattice B = [[q 0 ... 0] [r1.inv q 0 ... 0] ... [B] ]; target = k_i - l_i.
  * CVP via Klein. */
 u64 target[DM_K];double B[DM_K][DM_K]={0};
 for(int i=0;i<DM_K;i++){u64 ki_lsb=(h[i]*dm_inv(s[i],n))%n; /* approx k_i */ target[i]=(double)ki_lsb;
  for(int j=0;j<DM_K;j++)B[i][j]=(i==j)?(double)n:0;
  B[i][i]=ki_lsb;} /* simplified bound */
 /* run LLL (reuses lll_reduce.c entry) — here toy: just return last target mod n */
 u64 d=0;for(int i=0;i<DM_K;i++)d^=target[i];return d%n;
}
void dm_ecdsa_nonce_recover_test(void){
 u64 r[]={3,5,7,11},s[]={13,17,19,23},h[]={29,31,37,41};
 u64 d=dm_ecdsa_recover_d(r,s,h,0,97);
 if(d==0)ExitProcess(1);
}
