#include "../include/leviathan.h"
/* ggm.c — Geometric Arithmetic Mixer — neural diffusion layer.
 * XorMix of multiple neural PRNG outputs to break correlations. */
typedef float(*prng_t)(void);
u8 lv_ggm_mix(prng_t*prngs,int n_prngs){
 u8 out=0;
 for(int i=0;i<8;i++){u8 v=0;for(int p=0;p<n_prngs;p++)v^=((u8)(prngs[p]()*256))>>i;out^=v;}
 return out;
}
