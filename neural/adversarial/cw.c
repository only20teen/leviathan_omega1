#include "../include/leviathan.h"
/* cw.c — Carlini-Wagner L2 attack (binary-search over c).
 * Objective: ||δ||_2^2 + c * f(x+δ), where f returns ReLU-based loss. */
float lv_cw_loss(const float*logits,int n,int target){float mx=0;
 for(int i=0;i<n;i++){if(i!=target){float m=logits[i]-logits[target];if(m>mx)mx=m;}}
 return mx;}
void lv_cw_perturb(float*x,const float*x_orig,const float*grad,const float*logits,int n,int target,float c,float lr){
 float loss=lv_cw_loss(logits,n,target);if(loss<=0)return; /* already misclassified */
 for(int i=0;i<n;i++){/* grad_f = -1 if i==target else 1 */ float dir=(i==target)?-1.0f:1.0f;
  /* update: δ_i -= lr * (2*δ_i + c * grad_i * dir) */
  x[i]-=lr*(2.0f*(x[i]-x_orig[i])+c*grad[i]*dir);
  if(x[i]<0)x[i]=0;if(x[i]>1)x[i]=1;
 }
}
