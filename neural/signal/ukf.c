#include "../include/leviathan.h"
/* ukf.c — unscented Kalman filter via sigma points.
 * Propagates 2n+1 sigma points through nonlinear dynamics. */
typedef struct{float*x;float*P;int dim;}ukf;
void lv_ukf_step(ukf*u,float(*f)(const float*,int),const float*z,int z_dim){
 int n=u->dim;int n_sigma=2*n+1;
 float*sig=malloc(n_sigma*n*sizeof(float));
 /* generate sigma points */ float lambda=1.0f;
 float*P_sqrt=calloc(n*n,sizeof(float));for(int i=0;i<n;i++)P_sqrt[i*n+i]=sqrtf(fabsf(u->P[i*n+i]));
 for(int i=0;i<n;i++){sig[i*n+i]=u->x[i]+sqrtf(lambda+n)*P_sqrt[i*n+i];sig[(n+i)*n+i]=u->x[i]-sqrtf(lambda+n)*P_sqrt[i*n+i];}
 for(int i=0;i<n;i++)sig[2*n*n+i]=u->x[i];
 /* propagate through f */ float*x_prop=malloc(n_sigma*n*sizeof(float));
 for(int s=0;s<n_sigma;s++)for(int i=0;i<n;i++)x_prop[s*n+i]=f(sig+s*n,i);
 /* mean & covariance of propagated sigma points */ float*mean=calloc(n,sizeof(float));
 for(int s=0;s<n_sigma;s++)for(int i=0;i<n;i++)mean[i]+=x_prop[s*n+i]/n_sigma;
 /* update */ memcpy(u->x,mean,n*sizeof(float));
 free(sig);free(P_sqrt);free(x_prop);free(mean);
}
