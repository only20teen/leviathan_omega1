#include "../include/leviathan.h"
/* gf2_8_tables.c — precompute GF(2^8) log/exp/inv tables used by AES-like
 * substitution boxes. Avoids runtime field math during SBOX lookups. */
static u8 dm_gf2_mul(u8 a,u8 b){u8 p=0;while(b){if(b&1)p^=a;a=(a<<1)^((a&0x80)?0x1B:0);b>>=1;}return p;}
static u8 exp_t[256],log_t[256],inv_t[256];
void dm_gf2_init_tables(void){
 u8 x=1;for(int i=0;i<255;i++){exp_t[i]=x;log_t[x]=i;x=dm_gf2_mul(x,3);}
 for(int i=0;i<256;i++){if(!i){inv_t[i]=0;continue;}
  /* x * x^(253) = x^(254) = x^-1 in GF(2^8) by Fermat */
  u8 inv=1,v=i;for(int k=0;k<6;k++){inv=dm_gf2_mul(inv,inv);inv=dm_gf2_mul(inv,v);}inv_t[i]=inv;}
}
void dm_gf2_8_test(void){dm_gf2_init_tables();if(exp_t[log_t[5]]!=5)ExitProcess(1);if(dm_gf2_mul(7,inv_t[7])!=1)ExitProcess(1);}
