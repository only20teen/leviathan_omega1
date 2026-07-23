#include "../include/leviathan.h"
/* gan_steal.c — active learning with surrogate GAN data.
 * Generator produces diverse queries; victim labels them; surrogate trains. */
typedef float(*victim_t)(const float*,int);
typedef struct{float*W;int in_dim,out_dim;}surr_mlp;
void lv_gan_steal_step(surr_mlp*s,const float*z,float(*victim)(const float*,int),int n,float lr){
 /* generator: z → x (identity for simplicity; real GAN trains a generator) */
 float*x=(float*)z;int label=(int)victim(x,0);
 /* train surrogate */ float*logits=malloc(s->out_dim*sizeof(float));
 for(int c=0;c<s->out_dim;c++){float v=0;for(int i=0;i<n;i++)v+=s->W[c*n+i]*x[i];logits[c]=v;}
 float mx=logits[0];for(int c=1;c<s->out_dim;c++)if(logits[c]>mx)mx=logits[c];
 float sum=0;for(int c=0;c<s->out_dim;c++){logits[c]=expf(logits[c]-mx);sum+=logits[c];}
 for(int c=0;c<s->out_dim;c++)logits[c]/=sum;
 for(int c=0;c<s->out_dim;c++){float g=logits[c]-(c==label?1.0f:0.0f);
  for(int i=0;i<n;i++)s->W[c*n+i]-=lr*g*x[i];}
 free(logits);
}
