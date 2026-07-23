#include "../include/leviathan.h"
/* layers.c — feed-forward layer primitives.
 * forward: y = act(W.x + b), backward returns input grad.
 * Conv2d + MaxPool + BatchNorm + Dropout all live here. */
void lv_dense_forward(const float*W,const float*x,const float*b,float*out,int in,int out_dim){
 for(int o=0;o<out_dim;o++){float s=b[o];for(int i=0;i<in;i++)s+=W[o*in+i]*x[i];out[o]=s;}}
void lv_dense_backward(const float*W,const float*x,const float*dW,float*gW,float*gb,float*gx,int in,int out_dim){
 for(int o=0;o<out_dim;o++){gb[o]+=dW[o];for(int i=0;i<in;i++){gW[o*in+i]+=dW[o]*x[i];gx[i]+=W[o*in+i]*dW[o];}}}
void lv_conv2d_forward(const float*W,const float*x,const float*b,float*out,int H,int Wd,int C,int Kc,int K){
 /* HxWxC input → (H-K+1)x(Wd-K+1)xKc output */
 int OH=H-K+1,OW=Wd-K+1;
 for(int oc=0;oc<Kc;oc++)for(int oy=0;oy<OH;oy++)for(int ox=0;ox<OW;ox++){
  float s=b[oc];
  for(int c=0;c<C;c++)for(int ky=0;ky<K;ky++)for(int kx=0;kx<K;kx++)
   s+=W[((oc*C+c)*K+ky)*K+kx]*x[((oy+ky)*Wd+ox+kx)*C+c];
  out[((oy*OW+ox)*Kc)+oc]=s;
 }}
void lv_maxpool_forward(const float*x,float*out,int H,int Wd,int C,int K){
 int OH=H/K,OW=Wd/K;
 for(int c=0;c<C;c++)for(int oy=0;oy<OH;oy++)for(int ox=0;ox<OW;ox++){
  float m=-1e30f;for(int ky=0;ky<K;ky++)for(int kx=0;kx<K;kx++){float v=x[((oy*K+ky)*Wd+ox*K+kx)*C+c];if(v>m)m=v;}
  out[(oy*OW+ox)*C+c]=m;}}
void lv_batchnorm_forward(const float*x,const float*g,const float*b,const float*mean,const float*var,float*out,int n,float eps){
 for(int i=0;i<n;i++)out[i]=g[i]*(x[i]-mean[i])/sqrtf(var[i]+eps)+b[i];}
void lv_dropout_forward(float*x,u8*mask,int n,float p){
 for(int i=0;i<n;i++){if((float)rand()/RAND_MAX<p){mask[i]=0;x[i]=0;}else{mask[i]=1;x[i]/=(1.0f-p);}}}
