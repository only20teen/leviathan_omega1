#include "../include/leviathan.h"
/* bci_defense.c — adversarial-EEG detection + filtering.
 * Detection: classify input as adversarial if neighbor norm exceeds threshold.
 * Filtering: detect perturbation period and reconstruct via median filter. */
int lv_bci_detect_adv(const float*eeg,int n,float thr){
 float norm=0;for(int i=1;i<n;i++){float d=eeg[i]-eeg[i-1];norm+=d*d;}
 return norm>thr*n;
}
void lv_bci_median_filter(const float*in,float*out,int n,int w){
 int h=w/2;
 for(int i=0;i<n;i++){float buf[64];int c=0;
  for(int j=-h;j<=h;j++){int idx=i+j;if(idx>=0&&idx<n)buf[c++]=in[idx];else buf[c++]=in[idx<0?0:n-1];}
  /* simple sort for median */ for(int a=0;a<c;a++)for(int b=a+1;b<c;b++)if(buf[b]<buf[a]){float t=buf[a];buf[a]=buf[b];buf[b]=t;}
  out[i]=buf[c/2];
 }
}
