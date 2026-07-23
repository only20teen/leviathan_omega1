#include "../include/leviathan.h"
/* affect_read.c — EEG-based affect classifier (valence/arousal).
 * Extract alpha/beta asymmetry → valence; beta power → arousal. */
void lv_affect_read(const float*eeg,int n,float fs,float*valence,float*arousal){
 /* split band-pass: alpha 8-13, beta 13-30 — naive via DFT magnitude sum */
 float alpha_pow=0,beta_pow=0;float asym_frontal=0;int mid=n/2;
 for(int k=1;k<n/2;k++){float f=k*fs/n;float re=eeg[k],im=eeg[n-k];
  float mag=sqrtf(re*re+im*im);
  if(f>=8&&f<13){alpha_pow+=mag;if(k<n/2)asym_frontal+=mag;}
  if(f>=13&&f<=30)beta_pow+=mag;
 }
 *valence=(asym_frontal/alpha_pow)*0.5f;*arousal=logf(beta_pow+1e-9f);
}
