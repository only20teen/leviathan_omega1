#include "../include/leviathan.h"
/* pca.c — PCA via SVD (Jacobi eigenvalue iteration on covariance). */
void lv_pca_jacobi(const float*X,int n_samples,int dim,float*components,float*eigenvalues){
 float*mean=calloc(dim,sizeof(float));for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)mean[i]+=X[s*dim+i];
 for(int i=0;i<dim;i++)mean[i]/=n_samples;
 float*cov=calloc(dim*dim,sizeof(float));for(int s=0;s<n_samples;s++)for(int i=0;i<dim;i++)for(int j=0;j<dim;j++)cov[i*dim+j]+=(X[s*dim+i]-mean[i])*(X[s*dim+j]-mean[j])/n_samples;
 /* Jacobi eigenvalue decomposition */ for(int iter=0;iter<100;iter++){int p=0,q=1;
  for(int i=0;i<dim;i++)for(int j=i+1;j<dim;j++)if(fabsf(cov[i*dim+j])>fabsf(cov[p*dim+q])){p=i;q=j;}
  if(fabsf(cov[p*dim+q])<1e-9f)break;
  float theta=0.5f*atan2f(2*cov[p*dim+q],cov[p*dim+p]-cov[q*dim+q]);
  float c=cosf(theta),s=sinf(theta);
  for(int i=0;i<dim;i++){float ip=cov[i*dim+p],iq=cov[i*dim+q];cov[i*dim+p]=c*ip+s*iq;cov[i*dim+q]=-s*ip+c*iq;}
  for(int i=0;i<dim;i++){float pi=cov[p*dim+i],qi=cov[q*dim+i];cov[p*dim+i]=c*pi+s*qi;cov[q*dim+i]=-s*pi+c*qi;}
 }
 /* sort by descending eigenvalue (diagonal entries) */ int*idx=malloc(dim*sizeof(int));for(int i=0;i<dim;i++)idx[i]=i;
 for(int i=0;i<dim;i++)for(int j=i+1;j<dim;j++)if(cov[idx[j]*dim+idx[j]]>cov[idx[i]*dim+idx[i]]){int t=idx[i];idx[i]=idx[j];idx[j]=t;}
 for(int c=0;c<dim;c++){eigenvalues[c]=cov[idx[c]*dim+idx[c]];for(int i=0;i<dim;i++)components[c*dim+i]=(i==idx[c])?1:0;}
 free(mean);free(cov);free(idx);
}
