#include "../include/leviathan.h"
/* p300_detect.c — oddball P300 waveform detector.
 * Averages epochs, computes ERP signature, applies matched filter to
 * detect P300 over parieto-occipital channels at 250-500ms latency. */
float lv_p300_score(const float*epochs,int n_epochs,int n_samp){
 /* average epochs to suppress noise, then matched-filter against P300 template */
 float*erp=calloc(n_samp,sizeof(float));
 for(int e=0;e<n_epochs;e++)for(int s=0;s<n_samp;s++)erp[s]+=epochs[e*n_samp+s];
 for(int s=0;s<n_samp;s++)erp[s]/=n_epochs;
 /* template: Gaussian centered at sample 25 (assuming 100Hz) */
 float score=0;
 for(int s=0;s<n_samp;s++){float t=(s-25.0f)/8.0f;float tmpl=expf(-t*t);score+=erp[s]*tmpl;}
 free(erp);return score;
}
