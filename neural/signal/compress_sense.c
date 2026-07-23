#include "../include/leviathan.h"
/* compress_sense.c — compressed sensing L1 recovery via ISTA.
 * Solves min ||Ax - y||^2 + lambda * ||x||_1. */
void lv_cs_ista(const float*A,const float*y,int m,int n,float lambda,float*x,int steps,float lr){
 for(int i=0;i<n;i++)x[i]=0;
 for(int s=0;s<steps;s++){/* gradient step */ float*grad=calloc(n,sizeof(float));
  for(int i=0;i<m;i++){float Ax=0;for(int j=0;j<n;j++)Ax+=A[i*n+j]*x[j];float r=Ax-y[i];
   for(int j=0;j<n;j++)grad[j]+=A[i*n+j]*r;}
  /* proximal step: soft threshold */ for(int j=0;j<n;j++){float v=x[j]-lr*grad[j];
   float thresh=lr*lambda;x[j]=(v>thresh)?v-thresh:((v<-thresh)?v+thresh:0);}
  free(grad);
 }
}
