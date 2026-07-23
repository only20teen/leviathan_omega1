#include "../include/leviathan.h"
/* dual_ec_backdoor.c — Dual_EC_DRBG-style backdoored PRNG paradigm.
 * State s → next state s' = (s*x) mod p where x is trapdoor. Anyone who
 * knows x can predict next state. Demonstrates the dual-EC weakness
 * without actually using the NIST curves. */
typedef struct{u64 p;u64 P;u64 Q;u64 x;}dual_ec_ctx;
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
u64 dm_dual_ec_next(dual_ec_ctx*c,u64*s){
 u64 r=dm_powmod(c->Q,*s,c->p);*s=dm_powmod(c->P,r,c->p);return r;
}
/* trapdoor: x such that P = x*Q (in our toy: just x=dm_mulmod inverse) */
u64 dm_dual_ec_predict(dual_ec_ctx*c,u64 r_out){return dm_powmod(c->P, dm_mulmod(r_out,c->x,c->p),c->p);}
void dm_dual_ec_test(void){
 dual_ec_ctx c={104729,7,3,0};srand(1);
 /* find trapdoor: P = x*Q so x = P/Q mod (p-1) — toy */
 u64 inv=0;for(u64 i=1;i<c.p;i++)if((i*3)%(c.p-1)==7){inv=i;break;}
 c.x=inv;u64 s=rand()%c.p;u64 r=dm_dual_ec_next(&c,&s);u64 next=dm_dual_ec_predict(&c,r);(void)next;
}
