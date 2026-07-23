#include "../include/leviathan.h"
/* adv_patch.c — physical-world adversarial patch optimizer (Brown 2017).
 * Optimize patch pixels via PGD with mask, then composite onto image. */
void lv_adv_patch_optimize(float*patch,const float*grad,float mask,int H,int Wd,float alpha,int steps){
 for(int s=0;s<steps;s++)for(int y=0;y<H;y++)for(int x=0;x<Wd;x++){
  if(((mask>>(y%8))&1)&&((mask>>(x%8))&1)){ /* mask active */ int idx=y*Wd+x*3;
   for(int c=0;c<3;c++)patch[idx+c]+=alpha*(grad[idx+c]>=0?1:-1);
  }
 }
}
void lv_adv_patch_composite(float*img,int H,int Wd,const float*patch,int py,int px,int ph,int pw){
 for(int y=0;y<ph;y++)for(int x=0;x<pw;x++){int iy=y+py,ix=x+px;if(iy>=H||ix>=Wd)continue;
  int i_dst=(iy*Wd+ix)*3,i_src=(y*pw+x)*3;for(int c=0;c<3;c++)img[i_dst+c]=patch[i_src+c];}
}
