#include "../include/leviathan.h"
/* ssvep_detect.c — steady-state visual evoked potential decoder.
 * FFT over a window, picks the stimulus frequency with highest SNR. */
#define LV_N 256
void lv_fft256(float*re,float*im); /* in signal/fft.c */
int lv_ssvep_classify(const float*eeg,const float*stim_freqs,int n_stim){
 float re[LV_N],im[LV_N];
 for(int i=0;i<LV_N;i++){re[i]=eeg[i];im[i]=0;}
 lv_fft256(re,im);
 float mag[LV_N/2];for(int i=0;i<LV_N/2;i++)mag[i]=sqrtf(re[i]*re[i]+im[i]*im[i]);
 int best=0;float best_snr=0;
 for(int s=0;s<n_stim;s++){int bin=(int)(stim_freqs[s]*LV_N/256);if(bin<LV_N/2){if(mag[bin]>best_snr){best_snr=mag[bin];best=s;}}
 }
 return best;
}
