#include "../include/leviathan.h"
/* neuro_hash.c — Neural hash commitment.
 * Trains a network to output a fixed-length hash of input; commitment
 * opened by re-running the network. Not cryptographically collision-
 * resistant but adequate for covert channel tagging. */
void lv_neuro_hash(const float*input,const float*weights,int n,int hash_dim,u8*hash_out){
 for(int h=0;h<hash_dim;h++){float s=0;for(int i=0;i<n;i++)s+=weights[h*n+i]*input[i];hash_out[h/8]|=((s>0?1:0)<<(h%8));}
}
