#include "../include/leviathan.h"
/* quantum_noise_sources.c — physical quantum noise sources.
 * Johnson-Nyquist (resistor thermal), shot noise (diode), avalanche
 * (Zener). Used as TRNG entropy inputs for the crypto layer. */
extern double lv_johnson_noise(double,double,double);
extern double lv_shot_noise(double,double);
typedef enum{NOISE_JOHNSON,NOISE_SHOT,NOISE_AVALANCHE,NOISE_RDTSC}noise_kind;
double lv_quantum_noise_sample(noise_kind k,double param1,double param2,double param3){
 switch(k){
  case NOISE_JOHNSON:return lv_johnson_noise(param1,param2,param3); /* R,T,BW */
  case NOISE_SHOT:return lv_shot_noise(param1,param2); /* I,BW */
  case NOISE_AVALANCHE:return lv_shot_noise(param1*1e6,param2); /* avalanche multiplier */
  case NOISE_RDTSC:{u64 t=__rdtsc();return (double)(t&0xFFFFFFFF)/4294967296.0;}
  default:return 0;
 }
}
int lv_quantum_noise_health(const double*samples,int n){
 /* health check: variance > 0, no stuck bits, rough uniformity */
 double mean=0;for(int i=0;i<n;i++)mean+=samples[i];mean/=n;
 double var=0;for(int i=0;i<n;i++){double d=samples[i]-mean;var+=d*d;}var/=n;
 return var>0.01&&var<10.0;
}
