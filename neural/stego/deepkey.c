#include "../include/leviathan.h"
/* deepkey.c — exponential weighting for key-binding (RIGA).
 * Watermark embedded in exponentially-weighted average of selected weights. */
typedef struct{int*indices;float*exps;int n;}deepkey;
void lv_deepkey_embed(float*weights,const deepkey*k,float target_avg,float lr){
 float avg=0,norm=0;for(int i=0;i<k->n;i++){avg+=k->exps[i]*weights[k->indices[i]];norm+=k->exps[i];}
 avg/=norm;float err=target_avg-avg;
 for(int i=0;i<k->n;i++){weights[k->indices[i]]+=lr*k->exps[i]*err;}
}
float lv_deepkey_verify(const float*weights,const deepkey*k){
 float avg=0,norm=0;for(int i=0;i<k->n;i++){avg+=k->exps[i]*weights[k->indices[i]];norm+=k->exps[i];}
 return avg/norm;
}
