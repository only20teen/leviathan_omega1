#include "../include/leviathan.h"
/* crt_interp.c — Chinese Remainder Theorem interpolation.
 * Given (a_i, m_i), reconstruct x mod M = product(m_i). */
typedef struct{u64 a,m;}crt_pair;
u64 dm_crt_interp(const crt_pair*pr,u32 n){
 u64 M=1;for(u32 i=0;i<n;i++)M*=pr[i].m;
 u64 x=0;
 for(u32 i=0;i<n;i++){
  u64 Mi=M/pr[i].m;
  /* inverse of Mi mod pr[i].m — Fermat for prime moduli; here use brute */
  u64 inv=0;for(u64 t=1;t<pr[i].m;t++)if((t*Mi)%pr[i].m==1){inv=t;break;}
  x=(x+pr[i].a*Mi%M*inv)%M;
 }
 return x;
}
void dm_crt_interp_test(void){crt_pair pr[]={{2,3},{3,5},{2,7}};if(dm_crt_interp(pr,3)!=23)ExitProcess(1);}
