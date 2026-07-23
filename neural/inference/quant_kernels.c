#include "../include/leviathan.h"
/* quant_kernels.c — int8 dot kernels (AVX-VNNI).
 * Faster than float on CPUs with VNNI; falls back to scalar. */
#ifdef __AVXVNNI__
#include <immintrin.h>
int lv_int8_dot_vnni(const i8*a,const i8*b,int n){
 __m256i acc=_mm256_setzero_si256();
 for(int i=0;i<n;i+=32){__m256i va=_mm256_loadu_si256((const __m256i*)(a+i));__m256i vb=_mm256_loadu_si256((const __m256i*)(b+i));
  acc=_mm256_dpbusd_epi32(_mm256_setzero_si256(),va,vb);}
 __m128i sum=_mm256_castsi256_si128(acc);sum=_mm_add_epi32(sum,_mm256_extracti128_si256(acc,1));
 int*tmp=(int*)&sum;return tmp[0]+tmp[1]+tmp[2]+tmp[3];
}
#else
int lv_int8_dot_vnni(const i8*a,const i8*b,int n){int s=0;for(int i=0;i<n;i++)s+=a[i]*b[i];return s;}
#endif
