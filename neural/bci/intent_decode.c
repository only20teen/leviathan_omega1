#include "../include/leviathan.h"
/* intent_decode.c — imagined-speech phoneme decoder.
 * Input: windowed EEG. Output: phoneme posterior probabilities.
 * Lightweight GRU classifier (H=64 hidden, P=40 phonemes). */
#define LV_P 40
#define LV_H 64
typedef struct{float*Wxr,*Wxz,*Wxn,*Whr,*Whz,*Whn,*Why;}is_rnn;
void lv_intent_decode(const is_rnn*m,const float*eeg,int T,float*post){
 float h[LV_H]={0};
 for(int t=0;t<T;t++){
  for(int k=0;k<LV_H;k++){
   float r=0,z=0,n=0;
   for(int j=0;j<64;j++){r+=m->Wxr[k*64+j]*eeg[t*64+j];z+=m->Wxz[k*64+j]*eeg[t*64+j];n+=m->Wxn[k*64+j]*eeg[t*64+j];}
   for(int j=0;j<LV_H;j++){r+=m->Whr[k*LV_H+j]*h[j];z+=m->Whz[k*LV_H+j]*h[j];}
   r=1/(1+expf(-r));z=1/(1+expf(-z));float hh=0;
   for(int j=0;j<LV_H;j++)hh+=m->Whn[k*LV_H+j]*r*h[j];
   n=tanhf(n+hh);h[k]=(1-z)*h[k]+z*n;
  }
 }
 for(int p=0;p<LV_P;p++){float s=0;for(int j=0;j<LV_H;j++)s+=m->Why[p*LV_H+j]*h[j];post[p]=s;}
 float mx=0;for(int p=0;p<LV_P;p++)if(post[p]>mx)mx=post[p];
 for(int p=0;p<LV_P;p++)post[p]=expf(post[p]-mx);
 float sm=0;for(int p=0;p<LV_P;p++)sm+=post[p];
 for(int p=0;p<LV_P;p++)post[p]/=sm;
}
