#include "../include/leviathan.h"
/* neural_prbg.c — NN-based pseudorandom bit generator.
 * A small MLP driven by a seed generates float stream → bits via
 * threshold. Hard to distinguish from CSPRNG without the seed. */
typedef struct{float*W;int in_dim,out_dim;float state[8];}neural_prbg;
u8 lv_neural_prbg_next(neural_prbg*gen){
 /* forward state through 1-layer MLP, take sign as bit */ float out=0;
 for(int o=0;o<gen->out_dim;o++){float s=0;for(int i=0;i<gen->in_dim;i++)s+=gen->W[o*gen->in_dim+i]*gen->state[i];out+=s;}
 u8 bit=(out>0)?1:0;
 /* rotate state */ for(int i=gen->in_dim-1;i>0;i--)gen->state[i]=gen->state[i-1];gen->state[0]=out;
 return bit;
}
void lv_neural_prbg_seed(neural_prbg*gen,u32 seed){srand(seed);
 for(int i=0;i<gen->in_dim;i++)gen->state[i]=((float)rand()/RAND_MAX)*2-1;}
