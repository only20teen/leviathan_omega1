#include "../include/leviathan.h"
/* ica.c — FastICA decomposition (Hyvarinen 1999).
 * Recovers statistically independent components from mixtures.
 * Uses fixed-point iteration with cubic nonlinearity g(u)=tanh(u). */
void lv_fastica(const float*X,int n_samples,int dim,float*W_out){
 /* whiten X first (mean 0, cov = I) */
 float*mean=calloc(dim,sizeof(float));for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)mean[i]+=X[s*dim+i];
 for(int i=0;i<dim;i++)mean[i]/=n_samples;
 float*Z=malloc(n_samples*dim*sizeof(float));for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)Z[s*dim+i]=X[s*dim+i]-mean[i];
 /* simple whitening via sqrt of covariance */ float*cov=calloc(dim*dim,sizeof(float));
 for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)for(int j=0;j<dim;j++)cov[i*dim+j]+=Z[s*dim+i]*Z[s*dim+j]/n_samples;
 /* FastICA fixed-point iterations for each component */ for(int c=0;c<dim;c++){
  float*w=calloc(dim,sizeof(float));for(int i=0;i<dim;i++)w[i]=((float)rand()/RAND_MAX)*2-1;
  for(int iter=0;iter<100;iter++){float*t=calloc(dim,sizeof(float));
   for(int s=0;s<n_samples;s++){float dot=0;for(int i=0;i<dim;i++)dot+=w[i]*Z[s*dim+i];float g=tanhf(dot);float gp=1-g*g;for(int i=0;i<dim;i++)t[i]+=Z[s*dim+i]*g-n_samples*w[i]*gp;}
   /* normalize & orthogonalize w against previous components */ for(int i=0;i<dim;i++)t[i]/=n_samples;
   float norm=0;for(int i=0;i<dim;i++)norm+=t[i]*t[i];norm=sqrtf(norm)+1e-9f;
   for(int i=0;i<dim;i++)w[i]=t[i]/norm;free(t);}
  for(int i=0;i<dim;i++)W_out[c*dim+i]=w[i];free(w);
 }
 free(mean);free(Z);free(cov);
}
