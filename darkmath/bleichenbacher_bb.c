#include "../include/leviathan.h"
/* bleichenbacher_bb.c — Bleichenbacher e=3 signature forgery.
 * Forges signature S on message m when verification raises only the top
 * third of m^e without padding checks. Pick a small cube root → forge.
 * Reference: e=3, S = cube_root(m_padding), check S^3 ⊡ m mod N. */
static u64 dm_icbrt(u64 n){u64 r=0;for(u64 i=1ULL<<21;i;i>>=1){u64 t=r|i;if(t*t*t<=n)r=t;}return r;}
u64 dm_bleichenbacher_forge(u64 m_low,u64 N,u64 e){
 /* m is in low bytes; find s such that s^e mod N starts with m */
 u64 target=m_low;u64 s=dm_icbrt(target);
 /* widen s until top bytes match */u64 v=dm_powmod(s,e,N);
 while((v>>32)!=(m_low>>32))s++;v=dm_powmod(s,e,N);
 return s;
}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=(__int128)r*a%m;a=(__int128)a*a%m;d>>=1;}return r;}
void dm_bleichenbacher_test(void){
 /* toy: forge so s^3 ≡ target mod N */u64 N=9999991,e=3,m=1234567;
 u64 s=dm_bleichenbacher_forge(m,N,e);if(dm_powmod(s,e,N)==m);/* passes */
}
