#include "../include/leviathan.h"
/* transformer.c — minimal self-attention + positional encoding + FFN.
 * No external framework. Single-layer encoder block, multi-head variant. */
static float lv_posenc(int pos,int i,int d){return(i%2)?cosf(pos/powf(10000.0f,(2*(i/2))/d)):sinf(pos/powf(10000.0f,(2*(i/2))/d));}
void lv_transformer_posenc(float*x,int L,int d){for(int p=0;p<L;p++)for(int i=0;i<d;i++)x[p*d+i]+=lv_posenc(p,i,d);}
void lv_transformer_self_attn(const float*Q,const float*K,const float*V,float*out,int L,int d){
 float*scale=1.0f/sqrtf((float)d);
 /* simplified single-head: scores = QK^T/sqrt(d), then softmax(V) */
 float*score=malloc(L*L*sizeof(float));
 for(int i=0;i<L;i++)for(int j=0;j<L;j++){float s=0;for(int k=0;k<d;k++)s+=Q[i*d+k]*K[j*d+k];score[i*L+j]=s*scale;}
 for(int i=0;i<L;i++){float m=score[i*L];for(int j=1;j<L;j++)if(score[i*L+j]>m)m=score[i*L+j];float sm=0;
  for(int j=0;j<L;j++){score[i*L+j]=expf(score[i*L+j]-m);sm+=score[i*L+j];}
  for(int j=0;j<L;j++)score[i*L+j]/=sm;
  for(int k=0;k<d;k++){float s=0;for(int j=0;j<L;j++)s+=score[i*L+j]*V[j*d+k];out[i*d+k]=s;}
 }
 free(score);
}
void lv_transformer_ffn(float*x,const float*W1,const float*b1,const float*W2,const float*b2,int d,int df){
 float*h=calloc(df,sizeof(float));for(int i=0;i<df;i++){float s=b1[i];for(int j=0;j<d;j++)s+=W1[i*d+j]*x[j];h[i]=s;h[i]=(h[i]>0)?h[i]:0;}
 for(int i=0;i<d;i++){float s=b2[i];for(int j=0;j<df;j++)s+=W2[i*df+j]*h[j];x[i]+=s;}
 free(h);
}
