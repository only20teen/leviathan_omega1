#include "../include/leviathan.h"
/* adversarial_keys.c — keys encoded as adversarial examples.
 * A model is trained to be a "key extractor": given a perturbed input
 * image, it outputs the secret key. Without the right perturbation,
 * the output is random. */
typedef struct{float*W;int in_dim,key_dim;}adv_key_model;
void lv_adv_key_extract(const adv_key_model*m,const float*x,u8*key){
 for(int k=0;k<m->key_dim;k++){float s=0;for(int i=0;i<m->in_dim;i++)s+=m->W[k*m->in_dim+i]*x[i];
  key[k/8]|=((s>0?1:0)<<(k%8));}
}
