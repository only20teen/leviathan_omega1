#include "../include/leviathan.h"
/* data_vali_bypass.c — bypass of FL data validation.
 * Crafts poisoned samples that pass per-sample validation (within
 * sample-distribution envelope) but carry a backdoor signature in
 * a low-variance direction. */
void lv_data_vali_poison_sample(float*sample,int n,const float*mean,const float*std,float epsilon){
 /* keep Mahalanobis distance small: shift along principal axis only */ for(int i=0;i<n;i++){
  float delta=epsilon*std[i];
  if(sample[i]-mean[i]>0)delta=-delta; /* push toward distribution center */
  sample[i]+=delta;if(sample[i]<0)sample[i]=0;if(sample[i]>1)sample[i]=1;
 }
}
