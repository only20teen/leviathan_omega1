#include "../include/leviathan.h"
/* jsma.c — Jacobian-based Saliency Map Attack (Papernot 2016).
 * Iteratively modifies pixels with highest saliency for target class. */
void lv_jsma_perturb(float*x,const float*jacobian,int n,int target,int n_classes,float theta,int max_steps){
 for(int step=0;step<max_steps;step++){
  /* saliency map: pick pair (i,j) maximizing target-output saliency */
  int best_i=-1,best_j=-1;float best_sal=-1;
  for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){
   float s=jacobian[target*n+i]+jacobian[target*n+j];
   float anti=0;for(int k=0;k<n_classes;k++)if(k!=target)anti+=jacobian[k*n+i]+jacobian[k*n+j];
   float sal=s-anti;if(sal>best_sal){best_sal=sal;best_i=i;best_j=j;}
  }
  if(best_i<0)break;
  x[best_i]=(theta>0)?1.0f:0.0f;x[best_j]=(theta>0)?1.0f:0.0f;
 }
}
