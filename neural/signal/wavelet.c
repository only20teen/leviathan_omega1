#include "../include/leviathan.h"
/* wavelet.c — Haar + Daubechies-4 wavelet transform.
 * For EEG / image denoising. In-place over n=power of 2. */
static void lv_haar_pass(float*a,int n){
 float*tmp=malloc(n*sizeof(float));
 for(int i=0;i<n/2;i++){tmp[i]=(a[2*i]+a[2*i+1])*0.7071f;tmp[n/2+i]=(a[2*i]-a[2*i+1])*0.7071f;}
 memcpy(a,tmp,n*sizeof(float));free(tmp);
}
void lv_haar_dwt(float*a,int n){for(;n>1;n>>=1)lv_haar_pass(a,n);}
/* Daubechies-4 coefficients */
static const float lv_db4_lo[4]={-0.0106f,0.0328f,0.0308f,-0.1876f,-0.0281f,0.0059f,0.0059f,-0.0281f,-0.1876f,0.0308f,0.0328f,-0.0106f};
static const float lv_db4_hi[4]={0.0106f,-0.0328f,-0.0308f,0.1876f,0.0281f,-0.0059f,-0.0059f,0.0281f,0.1876f,-0.0308f,-0.0328f,0.0106f};
void lv_db4_dwt(float*a,int n){float*lo=calloc(n/2,sizeof(float));float*hi=calloc(n/2,sizeof(float));
 for(int i=0;i<n/2;i++){for(int k=0;k<12;k++){int idx=(2*i+k)%n;lo[i]+=a[idx]*lv_db4_lo[k];hi[i]+=a[idx]*lv_db4_hi[k];}}
 for(int i=0;i<n/2;i++){a[i]=lo[i];a[n/2+i]=hi[i];}free(lo);free(hi);
}
