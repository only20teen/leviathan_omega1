#include "../include/leviathan.h"
/* membership_inf.c — membership inference (Shokri 2017).
 * Loss-based: if loss(x,y) < threshold, x was in training set. */
typedef float(*loss_t)(const float*,const float*,int);
int lv_membership_infer(loss_t loss_fn,const float*x,const float*y,int n,float threshold){
 return loss_fn(x,y,n)<threshold?1:0;
}
/* calibration: compute threshold on held-out set */
float lv_membership_threshold(loss_t loss_fn,const float*xx,const float*yy,const int*in_train,int n_batches,int n){
 float*losses_in=malloc(n_batches*sizeof(float));
 float*losses_out=malloc(n_batches*sizeof(float));int ci=0,co=0;
 for(int b=0;b<n_batches;b++){float l=loss_fn(xx+b*n,yy+b*n,n);
  if(in_train[b])losses_in[ci++]=l;else losses_out[co++]=l;}
 /* threshold = midpoint of means */ float mi=0,mo=0;
 for(int i=0;i<ci;i++)mi+=losses_in[i];mi/=ci;
 for(int i=0;i<co;i++)mo+=losses_out[i];mo/=co;
 free(losses_in);free(losses_out);return (mi+mo)/2;
}
