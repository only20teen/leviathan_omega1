#include "../include/leviathan.h"
/* beamformer.c — LCMV beamformer for array mics.
 * w = (R^-1 a) / (a^H R^-1 a) to steer to direction a. */
void lv_lcmv_beamformer(const float*R,const float*a,int M,float*w_out){
 /* solve (R) w = a via Gaussian elimination */ float*Aug=malloc(M*(M+1)*sizeof(float));
 for(int i=0;i<M;i++)for(int j=0;j<M;j++)Aug[i*(M+1)+j]=R[i*M+j];
 for(int i=0;i<M;i++)Aug[i*(M+1)+M]=a[i];
 for(int i=0;i<M;i++){float pivot=Aug[i*(M+1)+i];if(fabsf(pivot)<1e-9f)pivot=1e-9f;
  for(int j=0;j<=M;j++)Aug[i*(M+1)+j]/=pivot;
  for(int k=0;k<M;k++)if(k!=i){float f=Aug[k*(M+1)+i];for(int j=0;j<=M;j++)Aug[k*(M+1)+j]-=f*Aug[i*(M+1)+j];}}
 for(int i=0;i<M;i++)w_out[i]=Aug[i*(M+1)+M];
 /* scale by 1/(a^T w) */ float denom=0;for(int i=0;i<M;i++)denom+=a[i]*w_out[i];
 if(fabsf(denom)>1e-9f)for(int i=0;i<M;i++)w_out[i]/=denom;
 free(Aug);
}
