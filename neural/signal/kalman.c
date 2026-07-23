#include "../include/leviathan.h"
/* kalman.c — linear Kalman filter.
 * x_k = F x_{k-1} + B u_k; predict + update with measurement z. */
typedef struct{float*x;float*P;int dim;}kalman;
void lv_kalman_predict(kalman*k,const float*F,const float*Q){
 /* x = F x; P = F P F^T + Q */ float*x_new=malloc(k->dim*sizeof(float));
 for(int i=0;i<k->dim;i++){x_new[i]=0;for(int j=0;j<k->dim;j++)x_new[i]+=F[i*k->dim+j]*k->x[j];}
 memcpy(k->x,x_new,k->dim*sizeof(float));free(x_new);
 /* simplified P update */ for(int i=0;i<k->dim*k->dim;i++)k->P[i]=k->P[i]+Q[i];
}
void lv_kalman_update(kalman*k,const float*z,const float*H,const float*R,int meas_dim){
 /* y = z - H x; S = H P H^T + R; K = P H^T S^-1; x = x + K y; P = (I - K H) P */ float*y=malloc(meas_dim*sizeof(float));
 for(int i=0;i<meas_dim;i++){y[i]=z[i];for(int j=0;j<k->dim;j++)y[i]-=H[i*k->dim+j]*k->x[j];}
 /* compute S (meas_dim x meas_dim) and invert */ float*S=malloc(meas_dim*meas_dim*sizeof(float));
 for(int i=0;i<meas_dim;i++)for(int j=0;j<meas_dim;j++){S[i*meas_dim+j]=R[i*meas_dim+j];
  for(int k1=0;k1<k->dim;k1++)for(int k2=0;k2<k->dim;k2++)S[i*meas_dim+j]+=H[i*k->dim+k1]*k->P[k1*k->dim+k2]*H[j*k->dim+k2];}
 /* for meas_dim=1, S is scalar */ if(meas_dim==1){float K_gain=0;for(int i=0;i<k->dim;i++)K_gain+=k->P[i]*H[i];
  S[0]=1.0f/(S[0]+1e-9f);for(int i=0;i<k->dim;i++)k->x[i]+=K_gain*S[0]*y[0];for(int i=0;i<k->dim*k->dim;i++)k->P[i]-=K_gain*(S[0])*H[i%k->dim]*k->P[i];}
 free(y);free(S);
}
