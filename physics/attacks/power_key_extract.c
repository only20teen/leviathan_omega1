#include "../include/leviathan.h"
/* power_key_extract.c — extract AES key from power traces.
 * Correlation Power Analysis (CPA): for each key guess, compute
 * Hamming weight of predicted SBOX output; correlate with measured power. */
static int lv_hw(u8 x){int c=0;while(x){c+=x&1;x>>=1;}return c;}
u8 lv_cpa_recover_byte(u8*pt,double*traces,int n_traces,int n_samples){
 int best_k=0;double best_c=0;
 for(int k=0;k<256;k++){double*hw=malloc(n_traces*sizeof(double));
  for(int t=0;t<n_traces;t++)hw[t]=lv_hw(pt[t]^k);
  double mh=0,mp=0;for(int t=0;t<n_traces;t++){mh+=hw[t];mp+=traces[t*n_samples];}mh/=n_traces;mp/=n_traces;
  double cov=0,vh=0,vp=0;for(int t=0;t<n_traces;t++){double dh=hw[t]-mh,dp=traces[t*n_samples]-mp;cov+=dh*dp;vh+=dh*dh;vp+=dp*dp;}
  double c=cov/sqrt(vh*vp);if(c>best_c){best_c=c;best_k=k;}free(hw);}
 return (u8)best_k;
}
