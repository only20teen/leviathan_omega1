#include "../include/leviathan.h"
/* sensory_inject.c — evoked-potential injection via tDCS-shaped pulses.
 * Pattern: short 1mA pulses at known EEG signatures trigger ERPs in
 * downstream consumer-grade headsets. Used to spoof intent readings. */
typedef struct{int n;float*amp;u32*us;}pulse_train;
void lv_sensory_inject_erp(pulse_train*pt,int target_bin,float stim_hz){
 /* shape pulse train to match visual-cortex response of stim_hz frequency */
 for(int i=0;i<pt->n;i++){float phase=2*M_PI*i*stim_hz/1000.0f;pt->amp[i]=0.001f*sinf(phase);pt->us[i]=i*1000;}
}
void lv_sensory_inject_p300(pulse_train*pt){
 /* single 300ms pulse to evoke P300 waveform downstream */
 for(int i=0;i<pt->n;i++)pt->amp[i]=(i<300)?0.002f:0;pt->us[i]=i*1000;
}
