#include "../include/leviathan.h"
/* im2col_gemm.c — im2col + GEMM convolution.
 * Expand image patches to columns, then GEMM with weights. */
void lv_im2col(const float*img,int H,int Wd,int C,int K,int OH,int OW,float*col){
 for(int c=0;c<C;c++)for(int ky=0;ky<K;ky++)for(int kx=0;kx<K;kx++)
  for(int oy=0;oy<OH;oy++)for(int ox=0;ox<OW;ox++)
   col[((c*K+ky)*K+kx)*OH*OW+oy*OW+ox]=img[((oy+ky)*Wd+ox+kx)*C+c];
}
void lv_conv2d_im2col(const float*img,const float*W,const float*b,float*out,int H,int Wd,int C,int Kc,int K){
 int OH=H-K+1,OW=Wd-K+1;float*col=malloc(C*K*K*OH*OW*sizeof(float));
 lv_im2col(img,H,Wd,C,K,OH,OW,col);
 /* W is (Kc, C*K*K); out = W @ col + b */ for(int oc=0;oc<Kc;oc++)for(int p=0;p<OH*OW;p++){float s=b[oc];
  for(int r=0;r<C*K*K;r++)s+=W[oc*C*K*K+r]*col[r*OH*OW+p];out[p*Kc+oc]=s;}
 free(col);
}
