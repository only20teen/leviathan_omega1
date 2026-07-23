#include "../include/leviathan.h"
/* fine_prune.c — Fine-Pruning backdoor mitigation.
 * Prune dormant neurons on clean data → reduces trigger capacity. */
typedef struct{float*acts;int*idx;int n;}neuron_rank;
void lv_fine_prune_rank(const float*activations,int n_samples,int dim,neuron_rank*ranking){
 /* rank neurons by activation magnitude on clean data (ascending) */
 float*avg=calloc(dim,sizeof(float));
 for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)avg[i]+=activations[s*dim+i];
 for(int i=0;i<dim;i++)avg[i]/=n_samples;
 ranking->idx=malloc(dim*sizeof(int));for(int i=0;i<dim;i++)ranking->idx[i]=i;
 /* simple selection sort ascending by avg */ for(int i=0;i<dim;i++)for(int j=i+1;j<dim;j++)
  if(avg[ranking->idx[j]]<avg[ranking->idx[i]]){int t=ranking->idx[i];ranking->idx[i]=ranking->idx[j];ranking->idx[j]=t;}
 ranking->acts=avg;ranking->n=dim;
}
void lv_fine_prune_apply(float*weights,int*idx,int dim,int n_prune,int out_dim){
 for(int i=0;i<n_prune;i++){int neuron=idx[i];for(int o=0;o<out_dim;o++)weights[o*dim+neuron]=0;}
}
