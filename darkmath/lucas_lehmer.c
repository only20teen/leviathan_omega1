#include "../include/leviathan.h"
/* lucas_lehmer.c — Mersenne prime test (p prime, M_p = 2^p - 1).
 * Lucas-Lehmer sequence: s_0=4, s_{i+1} = s_i^2 - 2 mod M_p. */
static u64 dm_ll_mulmod(u64 a,u64 b,u64 m){
 __int128 r=(__int128)a*b;return (u64)(r%m);
}
int dm_lucas_lehmer(u32 p){
 if(p==2)return 1;
 u64 M=((u64)1<<p)-1;u64 s=4;
 for(u32 i=0;i<p-2;i++)s=(dm_ll_mulmod(s,s,M)+M-2)%M;
 return s==0;
}
void dm_lucas_lehmer_test(void){if(!dm_lucas_lehmer(31))ExitProcess(1);if(dm_lucas_lehmer(11))ExitProcess(1);}
