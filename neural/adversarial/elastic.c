#include "../include/leviathan.h"
/* elastic.c — EAD: Elastic-Net Adversarial Attack (Chen 2018).
 * L1 + L2 regularization on perturbation, iterative shrinkage. */
static float lv_shrink(float v,float kappa){return v>0?(v-kappa>0?v-kappa:0):(v+kappa<0?v+kappa:0);}
void lv_ead_step(float*x,const float*x_orig,const float*grad,const float*logits,int n,int target,float c,float lr,float kappa){
 float loss=0;float mx=0;for(int i=0;i<n;i++)if(i!=target){float m=logits[i]-logits[target];if(m>mx)mx=m;}loss=mx;
 if(loss<=0)return;
 for(int i=0;i<n;i++){float dir=(i==target)?-1.0f:1.0f;
  float d=x[i]-x_orig[i];
  float g=2.0f*d+c*grad[i]*dir;
  x[i]-=lr*lv_shrink(g,kappa);
  if(x[i]<0)x[i]=0;if(x[i]>1)x[i]=1;
 }
}
