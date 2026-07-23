#include "../include/leviathan.h"
/* mipt.c — Model Inversion by Partitioning Targets (Fredrikson 2015).
 * Reconstructs representative inputs for each class by gradient ascent
 * on the class-confidence. */
typedef float(*conf_t)(const float*,int);
void lv_mipt_invert(float*x,int n,conf_t conf,int target,int steps,float lr){
 for(int s=0;s<steps;s++){
  float h=1e-4f;float c0=conf(x,target);
  float*grad=malloc(n*sizeof(float));
  for(int i=0;i<n;i++){float orig=x[i];x[i]=orig+h;grad[i]=(conf(x,target)-c0)/h;x[i]=orig;}
  float norm=0;for(int i=0;i<n;i++)norm+=grad[i]*grad[i];norm=sqrtf(norm)+1e-9f;
  for(int i=0;i<n;i++){x[i]+=lr*grad[i]/norm;if(x[i]<0)x[i]=0;if(x[i]>1)x[i]=1;}
  free(grad);
 }
}
