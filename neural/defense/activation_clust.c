#include "../include/leviathan.h"
/* activation_clust.c — activation clustering backdoor defense.
 * Cluster activations on clean labels; contaminated samples form
 * an outlier cluster. */
void lv_activation_clust(float*activations,int n,int dim,int*labels,int*is_poisoned){
 /* simplified k=2 means clustering */ float c0[64]={0},c1[64]={0};
 for(int i=0;i<dim;i++){c0[i]=activations[i];c1[i]=activations[n-1+i];}
 for(int iter=0;iter<20;iter++){int n0=0,n1=0;float sum0[64]={0},sum1[64]={0};
  for(int s=0;s<n;s++){float d0=0,d1=0;for(int i=0;i<dim;i++){float dd0=activations[s*dim+i]-c0[i];float dd1=activations[s*dim+i]-c1[i];d0+=dd0*dd0;d1+=dd1*dd1;}
   if(d0<d1){labels[s]=0;for(int i=0;i<dim;i++)sum0[i]+=activations[s*dim+i];n0++;}else{labels[s]=1;for(int i=0;i<dim;i++)sum1[i]+=activations[s*dim+i];n1++;}}
  for(int i=0;i<dim;i++){if(n0)c0[i]=sum0[i]/n0;if(n1)c1[i]=sum1[i]/n1;}
 }
 /* smaller cluster = poisoned */ int c0_count=0,c1_count=0;for(int s=0;s<n;s++){if(labels[s]==0)c0_count++;else c1_count++;}
 int poison_label=c0_count<c1_count?0:1;
 for(int s=0;s<n;s++)is_poisoned[s]=(labels[s]==poison_label);
}
