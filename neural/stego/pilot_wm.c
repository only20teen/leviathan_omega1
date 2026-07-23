#include "../include/leviathan.h"
/* pilot_wm.c — pilot-coefficient watermark (Uchida 2017).
 * Adds a regularization term during training that biases a set of
 * "pilot" weights toward a specific fingerprint. */
typedef struct{int*indices;float*targets;int n;}pilot_key;
void lv_pilot_wm_reg(float*grad,const float*weights,const pilot_key*key,float lambda){
 for(int i=0;i<key->n;i++){int idx=key->indices[i];grad[idx]+=lambda*(weights[idx]-key->targets[i]);}
}
int lv_pilot_wm_verify(const float*weights,const pilot_key*key){
 float corr=0;for(int i=0;i<key->n;i++){int idx=key->indices[i];corr+=(weights[idx]*key->targets[i]);}
 corr/=key->n;return corr>0.5f;
}
