#include "../include/leviathan.h"
/* lottery_ticket.c — Iterative Magnitude Pruning (IMP).
 * Train, prune lowest-magnitude fraction, re-init to original weights,
 * retrain. Repeat until subnetwork no longer trains well. */
void lv_lottery_ticket_step(float*weights,const float*init_w,int n,float prune_frac){
 /* find magnitude threshold */ int*idx=malloc(n*sizeof(int));for(int i=0;i<n;i++)idx[i]=i;
 /* simple selection sort for top-k magnitude — not efficient but functional */
 int k=(int)(n*(1-prune_frac));
 for(int i=0;i<k;i++){int mx=i;for(int j=i+1;j<n;j++)if(fabsf(weights[idx[j]])>fabsf(weights[idx[mx]]))mx=j;
  int t=idx[i];idx[i]=idx[mx];idx[mx]=t;}
 /* zero-out pruned weights, reset survivors to initial values */ char*keep=calloc(n,1);
 for(int i=0;i<k;i++)keep[idx[i]]=1;
 for(int i=0;i<n;i++){if(keep[i])weights[i]=init_w[i];else weights[i]=0;}
 free(idx);free(keep);
}
