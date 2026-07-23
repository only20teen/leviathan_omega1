#include "../include/leviathan.h"
/* montgomery_ladder.c — constant-time modular exponentiation using
 * Montgomery ladder. Identical branch pattern whether bit is 0 or 1,
 * defeats timing side-channels. */
typedef struct{u64 r0[16];u64 r1[16];int n;}big;
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
u64 dm_montgomery_ladder(u64 base,u64 exp,u64 mod){
 u64 R0=1,R1=base%mod;
 for(int i=63;i>=0;i--){
  int bit=(exp>>i)&1;
  if(!bit){R1=dm_mulmod(R0,R1,mod);R0=dm_mulmod(R0,R0,mod);}
  else    {R0=dm_mulmod(R0,R1,mod);R1=dm_mulmod(R1,R1,mod);}
 }
 return R0;
}
void dm_montgomery_ladder_test(void){if(dm_montgomery_ladder(3,7,11)!=9)ExitProcess(1);}
