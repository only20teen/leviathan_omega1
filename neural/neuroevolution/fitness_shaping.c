#include "../include/leviathan.h"
/* fitness_shaping.c — rank-cutoff / WANN shared-weight fitness shaping.
 * Maps raw fitness to rank-based shaping to encourage exploration. */
void lv_fitness_rank_shape(individual*pop,int n){
 /* sort by fitness descending */ for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(pop[j].fitness>pop[i].fitness){individual t=pop[i];pop[i]=pop[j];pop[j]=t;}
 /* assign rank-based shaped fitness */ float sum=0;for(int i=0;i<n;i++){float r=(float)i/(n-1);pop[i].fitness=r;sum+=r;}
 /* normalize */ for(int i=0;i<n;i++)pop[i].fitness/=sum;
}
/* WANN: shared-weight fitness = mean accuracy across sampled weight values */
float lv_wann_fitness(const float*weight_samples,int n_samples,const float*accuracies){
 float sum=0;for(int i=0;i<n_samples;i++)sum+=accuracies[i];
 return sum/n_samples;
}
