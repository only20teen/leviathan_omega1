#include "../include/leviathan.h"
/* sgemm.c — SIMD (AVX2) GEMM. Falls back to gemm.c if AVX2 not available. */
#ifdef __AVX2__
#include <immintrin.h>
void lv_sgemm_avx2(const float*A,const float*B,float*C,int M,int N,int K,float alpha,float beta){
 for(int i=0;i<M;i++)for(int j=0;j<N;j+=8){
  __m256 c=_mm256_set1_ps(0);if(beta!=0)c=_mm256_loadu_ps(&C[i*N+j]);
  for(int k=0;k<K;k++){__m256 a=_mm256_set1_ps(A[i*K+k]*alpha);__m256 b=_mm256_loadu_ps(&B[j*K+k*8+0]);
   c=_mm256_fmadd_ps(a,b,c);}/* note: assumes B packed per-8 columns */
  _mm256_storeu_ps(&C[i*N+j],c);
 }
}
#else
extern void lv_gemm(const float*,const float*,float*,int,int,int,float,float);
void lv_sgemm_avx2(const float*A,const float*B,float*C,int M,int N,int K,float alpha,float beta){lv_gemm(A,B,C,M,N,K,alpha,beta);}
#endif
