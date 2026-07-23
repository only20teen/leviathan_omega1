#include "../include/leviathan.h"
/* trt_fused.c — layer-fusion pseudo-pipeline.
 * Fuses conv+bn+relu into a single kernel call to avoid intermediate
 * memory traffic. */ 
typedef struct{float conv_scale;float bn_mean;float bn_var;float bn_gamma;float bn_beta;int has_relu;}fused_cbr;
void lv_trt_fused_cbr(const float*x,const float*W,const float*b,const fused_cbr*params,
                      float*out,int H,int Wd,int C,int Kc,int K,int oc){
 /* fused conv + bn + relu for single output channel */ int OH=H-K+1,OW=Wd-K+1;
 const fused_cbr*p=&params[oc];
 for(int oy=0;oy<OH;oy++)for(int ox=0;ox<OW;ox++){float s=b[oc];
  for(int c=0;c<C;c++)for(int ky=0;ky<K;ky++)for(int kx=0;kx<K;kx++)s+=W[((oc*C+c)*K+ky)*K+kx]*x[((oy+ky)*Wd+ox+kx)*C+c];
  /* batch norm */ float inv_std=1.0f/sqrtf(p->bn_var+1e-5f);s=p->bn_gamma*(s-p->bn_mean)*inv_std+p->bn_beta;
  if(p->has_relu&&s<0)s=0;
  out[(oy*OW+ox)*Kc+oc]=s;
 }
}
