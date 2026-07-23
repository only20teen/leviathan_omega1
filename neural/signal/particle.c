#include "../include/leviathan.h"
/* particle.c — particle filter (Sequential Monte Carlo).
 * Bootstrap filter with resampling via systematic resampling. */
typedef struct{float*particles;float*weights;int n;int dim;}particle_filter;
void lv_particle_step(particle_filter*pf,float(*transition)(const float*,int),float(*obs_lik)(const float*,const float*),const float*z){
 /* propagate particles */ for(int i=0;i<pf->n;i++)for(int d=0;d<pf->dim;d++)pf->particles[i*pf->dim+d]=transition(pf->particles+i*pf->dim,d);
 /* weight by observation likelihood */ float sum=0;for(int i=0;i<pf->n;i++){pf->weights[i]=obs_lik(pf->particles+i*pf->dim,z);sum+=pf->weights[i];}
 for(int i=0;i<pf->n;i++)pf->weights[i]/=sum;
 /* systematic resampling */ float*cdf=malloc(pf->n*sizeof(float));cdf[0]=pf->weights[0];for(int i=1;i<pf->n;i++)cdf[i]=cdf[i-1]+pf->weights[i];
 float*new_particles=malloc(pf->n*pf->dim*sizeof(float));float u=(float)rand()/(RAND_MAX*pf->n);int j=0;
 for(int i=0;i<pf->n;i++){while(u>cdf[j])j++;memcpy(new_particles+i*pf->dim,pf->particles+j*pf->dim,pf->dim*sizeof(float));u+=1.0f/pf->n;}
 memcpy(pf->particles,new_particles,pf->n*pf->dim*sizeof(float));
 for(int i=0;i<pf->n;i++)pf->weights[i]=1.0f/pf->n;
 free(cdf);free(new_particles);
}
float lv_particle_estimate(const particle_filter*pf){
 /* weighted mean of first dim */ float mean=0;for(int i=0;i<pf->n;i++)mean+=pf->particles[i*pf->dim]*pf->weights[i];return mean;
}
