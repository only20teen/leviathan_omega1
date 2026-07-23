#include "../include/leviathan.h"
/* shannon.c — Shannon entropy, KL divergence, mutual information. */
double lv_shannon_entropy(const double*p,int n){double H=0;for(int i=0;i<n;i++)if(p[i]>0)H-=p[i]*log2(p[i]);return H;}
double lv_kl_divergence(const double*p,const double*q,int n){double D=0;for(int i=0;i<n;i++)if(p[i]>0)D+=p[i]*log2(p[i]/(q[i]+1e-12));return D;}
double lv_mutual_information(const double*p_xy,int nx,int ny){double I=0;
 for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){double pxy=p_xy[i*ny+j];if(pxy<=0)continue;
  double px=0,py=0;for(int k=0;k<ny;k++)px+=p_xy[i*ny+k];for(int k=0;k<nx;k++)py+=p_xy[k*ny+j];
  I+=pxy*log2(pxy/(px*py));}return I;}
double lv_cross_entropy(const double*p,const double*q,int n){double H=0;for(int i=0;i<n;i++)if(p[i]>0)H-=p[i]*log2(q[i]+1e-12);return H;}
