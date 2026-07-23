#include "../include/leviathan.h"
/* gemm.c — cache-tiled naive GEMM. C = alpha * A @ B^T + beta * C.
 * All higher-level layers dispatch to this. */
#define LV_GEMM_BLOCK 64
void lv_gemm(const float*A,const float*B,float*C,int M,int N,int K,float alpha,float beta){
 for(int i=0;i<M;i++)for(int j=0;j<N;j++)C[i*N+j]*=beta;
 for(int ii=0;ii<M;ii+=LV_GEMM_BLOCK)for(int jj=0;jj<N;jj+=LV_GEMM_BLOCK)for(int kk=0;kk<K;kk+=LV_GEMM_BLOCK){
  int i_max=(ii+LV_GEMM_BLOCK>M)?M:ii+LV_GEMM_BLOCK;
  int j_max=(jj+LV_GEMM_BLOCK>N)?N:jj+LV_GEMM_BLOCK;
  int k_max=(kk+LV_GEMM_BLOCK>K)?K:kk+LV_GEMM_BLOCK;
  for(int i=ii;i<i_max;i++)for(int j=jj;j<j_max;j++){float s=0;
   for(int k=kk;k<k_max;k++)s+=A[i*K+k]*B[j*K+k];C[i*N+j]+=alpha*s;}
 }
}
