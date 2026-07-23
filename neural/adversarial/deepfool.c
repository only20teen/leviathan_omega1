#include "../include/leviathan.h"
/* deepfool.c — minimum-norm perturbation (Moosavi-Dezfooli 2016).
 * Linearizes the decision boundary locally, projects onto it. Caller
 * passes logits[n_classes] and grad[n_classes * n_features]. */
void lv_deepfool_perturb(float*x,const float*grad,const float*logits,int n_classes,int n,int target){
 float best_score=1e30f;int best_k=-1;
 for(int k=0;k<n_classes;k++){if(k==target)continue;
  float gnorm=0;for(int i=0;i<n;i++){float d=grad[k*n+i]-grad[target*n+i];gnorm+=d*d;}gnorm=sqrtf(gnorm);
  if(gnorm<1e-9f)continue;
  float f=logits[k]-logits[target];if(f<0)continue;
  float proj=f/(gnorm*gnorm);if(proj<best_score){best_score=proj;best_k=k;}
 }
 if(best_k<0)return;
 float diff_grad_norm=0;
 for(int i=0;i<n;i++){float d=grad[best_k*n+i]-grad[target*n+i];diff_grad_norm+=d*d;}diff_grad_norm=sqrtf(diff_grad_norm);
 if(diff_grad_norm<1e-9f)return;
 for(int i=0;i<n;i++)x[i]+=best_score*(grad[best_k*n+i]-grad[target*n+i])/diff_grad_norm;
}
