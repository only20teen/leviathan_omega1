#include "../include/leviathan.h"
/* grad_ascent_poison.c — gradient-ascent poison for backprop chain.
 * Poisons samples to maximize downstream loss on clean data; attacks
 * SGD via the chain-rule amplification. */
typedef float(*loss_t)(const float*,const float*,int);
void lv_grad_ascent_poison(float*sample,int n,loss_t loss_fn,const float*target,float lr,int steps){
 for(int s=0;s<steps;s++){float h=1e-4f;float l0=loss_fn(sample,target,n);
  float*grad=malloc(n*sizeof(float));
  for(int i=0;i<n;i++){float o=sample[i];sample[i]=o+h;grad[i]=(loss_fn(sample,target,n)-l0)/h;sample[i]=o;}
  for(int i=0;i<n;i++){sample[i]+=lr*grad[i];if(sample[i]<0)sample[i]=0;if(sample[i]>1)sample[i]=1;}
  free(grad);
 }
}
