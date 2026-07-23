#include "../include/leviathan.h"
/* aumi.c — Augmenting Unstable Model Inversion.
 * Composite many individually-unstable model inversions into a stable
 * estimate via averaging and variance trimming. */
void lv_aumi_compose(const float*inversions,int n_models,int n,float*out){
 /* trimmed mean per pixel: drop top & bottom 10% */ float*sorted=malloc(n_models*sizeof(float));
 for(int i=0;i<n;i++){for(int m=0;m<n_models;m++)sorted[m]=inversions[m*n+i];
  /* sort */ for(int a=0;a<n_models;a++)for(int b=a+1;b<n_models;b++)if(sorted[b]<sorted[a]){float t=sorted[a];sorted[a]=sorted[b];sorted[b]=t;}
  int trim=n_models/10;float sum=0;int c=0;
  for(int m=trim;m<n_models-trim;m++){sum+=sorted[m];c++;}
  out[i]=sum/c;
 }
 free(sorted);
}
