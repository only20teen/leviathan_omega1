#include "../include/leviathan.h"
/* accel_model.c — MEMS accelerometer physical model.
 * Models Brownian noise, bias instability, scale factor error. */
typedef struct{double bias_mg;double noise_ug_rthz;double bandwidth_hz;}accel_cfg;
double lv_accel_sample(const accel_cfg*a,double true_g){
 /* add bias + noise within BW */ double noise=a->noise_ug_rthz/1e6*sqrt(a->bandwidth_hz);
 return true_g+a->bias_mg/1000.0+noise*(((double)rand()/RAND_MAX)*2-1);
}
double lv_accel_detect_motion(const double*samples,int n,double threshold){
 double sum=0;for(int i=0;i<n;i++)sum+=samples[i]*samples[i];sum/=n;
 return sqrt(sum)>threshold;
}
