#include "../include/leviathan.h"
/* chaos_logistic.c — Logistic map PRNG x_{n+1} = r*x_n*(1-x_n).
 * Chaotic, sensitive to initial conditions. Provides low-bit-density
 * keystream that resists frequency analysis on short windows.
 * No SHA, no RC4, no static key — seed is r + x0 from rdtsc. */
static double lv_x=0.5,lv_r=3.999;
void dm_chaos_seed(u64 rdtsc){lv_x=((rdtsc&0xFFFFFFFF)/4294967296.0);lv_r=3.6+((rdtsc>>32)&0xFF)/256.0*0.39;}
u32 dm_chaos_u32(void){
 for(int i=0;i<32;i++)lv_x=lv_r*lv_x*(1.0-lv_x);
 u32 out=0;for(int i=0;i<32;i++){lv_x=lv_r*lv_x*(1.0-lv_x);out=(out<<1)|(u32)(lv_x*2.0);}
 return out;
}
void dm_chaos_logistic_test(void){dm_chaos_seed(__rdtsc());if(dm_chaos_u32()==dm_chaos_u32())ExitProcess(1);}
