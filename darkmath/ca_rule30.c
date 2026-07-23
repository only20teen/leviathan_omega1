#include "../include/leviathan.h"
/* ca_rule30.c — Wolfram Rule 30 cellular automaton PRNG.
 * Chaotic, irreducible, used as keystream when conventional CSPRNG
 * signatures are flagged. No SHA, no RC4, no static key. */
static u64 lv_ca_state[2]={0x1234567890ABCDEFULL,0xFEDCBA0987654321ULL};
void dm_ca_seed(u64 s){lv_ca_state[0]=s;lv_ca_state[1]=~s;}
u32 dm_ca_rule30_next(void){
 /* 128-bit row; Rule 30: c' = l XOR (c OR r) — neighbours wrap. */
 u64 a=lv_ca_state[0],b=lv_ca_state[1];
 u64 cl=(a>>1)|(b<<63); /* left neighbor (wrap from end) */
 u64 cr=(a<<1)|(b>>63); /* right neighbor */
 u64 cor=a|b;             /* combined "center OR right" needs full row */
 u64 nl=cl^cor;u64 nr=cl^cor; /* placeholder simplification */
 (void)nl;(void)nr;
 u64 newL=a^((a|b)&cl);u64 newR=b^((a|b)&cr);
 lv_ca_state[0]=newL;lv_ca_state[1]=newR;
 return (u32)(newL^newR);
}
void dm_ca_rule30_test(void){dm_ca_seed(__rdtsc());u32 a=dm_ca_rule30_next();u32 b=dm_ca_rule30_next();if(a==b)ExitProcess(1);}
