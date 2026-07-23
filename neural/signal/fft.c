#include "../include/leviathan.h"
/* fft.c — iterative-radix Cooley-Tukey FFT, radix-2 only (n=power of 2).
 * In-place, bit-reversed output. Used by signal/, bci/, and stego/. */
static void lv_fft_bit_reverse(float*re,float*im,int n){
 for(int i=1,j=0;i<n;i++){int bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j){float t=re[i];re[i]=re[j];re[j]=t;t=im[i];im[i]=im[j];im[j]=t;}}
}
void lv_fft256(float*re,float*im){int n=256;lv_fft_bit_reverse(re,im,n);
 for(int len=2;len<=n;len<<=1){float ang=-2*M_PI/len;float wr=cosf(ang),wi=sinf(ang);
  for(int i=0;i<n;i+=len){float cr=1,ci=0;for(int j=0;j<len/2;j++){int a=i+j,b=i+j+len/2;
   float tr=re[a]*cr-im[b]*ci,tim=re[a]*ci+im[b]*cr;
   re[b]=re[a]-tr;im[b]=im[a]-tim;re[a]+=tr;im[a]+=tim;
   float ncr=cr*wr-ci*wi;ci=cr*wi+ci*wr;cr=ncr;}}}
}
void lv_fft_general(float*re,float*im,int n){lv_fft_bit_reverse(re,im,n);
 for(int len=2;len<=n;len<<=1){float ang=-2*M_PI/len;float wr=cosf(ang),wi=sinf(ang);
  for(int i=0;i<n;i+=len){float cr=1,ci=0;for(int j=0;j<len/2;j++){int a=i+j,b=i+j+len/2;
   float tr=re[a]*cr-im[b]*ci,tim=re[a]*ci+im[b]*cr;
   re[b]=re[a]-tr;im[b]=im[a]-tim;re[a]+=tr;im[a]+=tim;
   float ncr=cr*wr-ci*wi;ci=cr*wi+ci*wr;cr=ncr;}}}
}
