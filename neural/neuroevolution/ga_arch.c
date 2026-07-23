#include "../include/leviathan.h"
/* ga_arch.c — fixed-topology GA over hyperparameters.
 * Population of architecture-encoding vectors; selection + crossover + mutation. */
typedef struct{float*params;int n;float fitness;}individual;
void lv_ga_init(individual*pop,int pop_size,int n_params){
 for(int i=0;i<pop_size;i++){pop[i].params=malloc(n_params*sizeof(float));
  for(int j=0;j<n;j++)pop[i].params[j]=((float)rand()/RAND_MAX)*2-1;pop[i].fitness=0;}
}
void lv_ga_select_tournament(individual*pop,int pop_size,individual*parents,int n_parents,int k){
 for(int i=0;i<n_parents;i++){int best=rand()%pop_size;
  for(int j=1;j<k;j++){int c=rand()%pop_size;if(pop[c].fitness>pop[best].fitness)best=c;}
  parents[i]=pop[best];}
}
void lv_ga_crossover(const individual*p1,const individual*p2,individual*child,int n){
 child->params=malloc(n*sizeof(float));
 for(int i=0;i<n;i++)child->params[i]=(rand()&1)?p1->params[i]:p2->params[i];
}
void lv_ga_mutate(individual*ind,float rate,int n){
 for(int i=0;i<n;i++)if((float)rand()/RAND_MAX<rate)ind->params[i]+=((float)rand()/RAND_MAX-0.5f)*0.1f;
}
