#include "../include/leviathan.h"
/* eeg_preprocess.c — band-pass + notch filter for raw EEG stream.
 * Band: 0.5-50Hz. Notch at 50Hz (EU) or 60Hz (US) for line noise. */
typedef struct{float a0,a1,a2,b0,b1,b2;}biquad;
biquad lv_eeg_bandpass(float lo,float hi,float fs){
 /* second-order Butterworth bandpass */ 
 float w1=2*M_PI*lo/fs,w2=2*M_PI*hi/fs;
 float bw=w2-w1,f0=sqrtf(w1*w2);float Q=f0/bw;
 float alpha=sinf(f0/(2*Q));
 biquad bq;bq.b0=alpha;bq.b1=0;bq.b2=-alpha;
 bq.a0=1+alpha;bq.a1=-2*cosf(f0);bq.a2=1-alpha;
 return bq;
}
void lv_eeg_filter(const biquad*q,const float*in,float*out,int n){
 float x1=0,x2=0,y1=0,y2=0;
 for(int i=0;i<n;i++){
  float x0=in[i];float y0=(q->b0*x0+q->b1*x1+q->b2*x2-q->a1*y1-q->a2*y2)/q->a0;
  out[i]=y0;x2=x1;x1=x0;y2=y1;y1=y0;
 }
}
biquad lv_eeg_notch(float f,float fs){float Q=35.0f;float w=2*M_PI*f/fs;float alpha=sinf(w)/(2*Q);
 biquad q;q.b0=alpha;q.b1=0;q.b2=-alpha;q.a0=1+alpha;q.a1=-2*cosf(w);q.a2=1-alpha;return q;}
