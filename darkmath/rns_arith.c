#include "../include/leviathan.h"
/* rns_arith.c — Residue Number System arithmetic for big-int operations.
 * Splits a number into residues mod pairwise-coprime moduli → parallel
 * add/mul with no carries. Speeds up RSA-style modular exponentiation. */
#define DM_RNS_K 5
static const u64 rns_mod[DM_RNS_K]={3,5,7,11,13};
static u64 rns_M=1;
void dm_rns_init(void){rns_M=1;for(int i=0;i<DM_RNS_K;i++)rns_M*=rns_mod[i];}
void dm_rns_encode(u64 x,u64 out[DM_RNS_K]){for(int i=0;i<DM_RNS_K;i++)out[i]=x%rns_mod[i];}
u64 dm_rns_decode(const u64 r[DM_RNS_K]){
 u64 x=0;
 for(int i=0;i<DM_RNS_K;i++){u64 Mi=rns_M/rns_mod[i];u64 inv=0;
  for(u64 t=1;t<rns_mod[i];t++)if((t*Mi)%rns_mod[i]==1){inv=t;break;}
  x+=r[i]*Mi*inv;}
 return x%rns_M;
}
void dm_rns_add(const u64 a[DM_RNS_K],const u64 b[DM_RNS_K],u64 out[DM_RNS_K]){for(int i=0;i<DM_RNS_K;i++)out[i]=(a[i]+b[i])%rns_mod[i];}
void dm_rns_mul(const u64 a[DM_RNS_K],const u64 b[DM_RNS_K],u64 out[DM_RNS_K]){for(int i=0;i<DM_RNS_K;i++)out[i]=(a[i]*b[i])%rns_mod[i];}
void dm_rns_test(void){dm_rns_init();u64 a[5],b[5];dm_rns_encode(15,a);dm_rns_encode(7,b);
 u64 s[5];dm_rns_add(a,b,s);if(dm_rns_decode(s)!=22)ExitProcess(1);
 u64 p[5];dm_rns_mul(a,b,p);if(dm_rns_decode(p)!=105)ExitProcess(1);}
