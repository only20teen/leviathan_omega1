#include "../include/leviathan.h"
/* square.c — Square Attack (Andriushchenko 2020).
 * Score-based, black-box: random square patches of varying size, accept if
 * confidence on target increases. No gradient needed. */
void lv_square_step(float*x,const float*x_orig,int H,int Wd,int C,int target,
                    float(*score)(const float*,int),float eps){
 for(int iter=0;iter<200;iter++){
  int h=rand()%(H/4)+1,w=rand()%(Wd/4)+1;
  int y=rand()%(H-h),x0=rand()%(Wd-w);
  float c[3];for(int k=0;k<3;k++)c[k]=(float)rand()/RAND_MAX*2*eps-eps;
  float before=score(x,target);
  for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)for(int k=0;k<3;k++)
   x[((y+yy)*Wd+x0+xx)*3+k]=x_orig[((y+yy)*Wd+x0+xx)*3+k]+c[k];
  float after=score(x,target);
  if(after<before)for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)for(int k=0;k<3;k++)
   x[((y+yy)*Wd+x0+xx)*3+k]=x_orig[((y+yy)*Wd+x0+xx)*3+k];
 }
}
