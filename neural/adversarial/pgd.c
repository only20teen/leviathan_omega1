#include "../include/leviathan.h"
/* pgd.c — Projected Gradient Descent (Madry 2017).
 * Iterative FGSM with L-inf ball projection. */
void lv_pgd_perturb(float*x,const float*x_orig,const float*grad,int n,float eps,float alpha,int steps){
 for(int s=0;s<steps;s++){
  for(int i=0;i<n;i++){x[i]+=alpha*(grad[i]>=0?1.0f:-1.0f);
   /* L-inf clip */ float d=x[i]-x_orig[i];if(d>eps)x[i]=x_orig[i]+eps;if(d<-eps)x[i]=x_orig[i]-eps;
   if(x[i]<0)x[i]=0;if(x[i]>1)x[i]=1;
  }
 }
}
