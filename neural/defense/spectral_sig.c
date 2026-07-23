#include "../include/leviathan.h"
/* spectral_sig.c — spectral signatures of poisoning defense.
 * Compute top eigenvector of covariance of activations; samples with
 * high projection onto this eigenvector are likely poisoned. */
void lv_spectral_sig(const float*activations,int n,int dim,float*scores){
 /* compute mean */ float*mean=calloc(dim,sizeof(float));
 for(int s=0;s<n;s++)for(int i=0;i<dim;i++)mean[i]+=activations[s*dim+i];
 for(int i=0;i<dim;i++)mean[i]/=n;
 /* power iteration on covariance */ float*v=calloc(dim,sizeof(float));
 for(int i=0;i<dim;i++)v[i]=((float)rand()/RAND_MAX)*2-1;
 for(int iter=0;iter<50;iter++){float*Av=calloc(dim,sizeof(float));
  for(int s=0;s<n;s++)for(int i=0;i<dim;i++)Av[i]+=v[i]*(activations[s*dim+i]-mean[i]);
  float norm=0;for(int i=0;i<dim;i++)norm+=Av[i]*Av[i];norm=sqrtf(norm)+1e-9f;
  for(int i=0;i<dim;i++)v[i]=Av[i]/norm;free(Av);}
 /* score = projection onto top eigenvector */ for(int s=0;s<n;s++){float p=0;for(int i=0;i<dim;i++)p+=v[i]*(activations[s*dim+i]-mean[i]);scores[s]=p;}
 free(mean);free(v);
}
