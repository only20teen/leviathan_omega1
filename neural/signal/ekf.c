#include "../include/leviathan.h"
/* ekf.c — extended Kalman filter.
 * Linearizes nonlinear dynamics about current state via Jacobian J(x). */
typedef struct{float*x;float*P;int dim;}ekf;
void lv_ekf_step(ekf*e,const float*J_F,const float*Q,const float*z,const float*J_H,const float*R,int z_dim){
 /* predict: x = f(x); P = J P J^T + Q */ float*x_new=malloc(e->dim*sizeof(float));
 for(int i=0;i<e->dim;i++){x_new[i]=0;for(int j=0;j<e->dim;j++)x_new[i]+=J_F[i*e->dim+j]*e->x[j];}
 memcpy(e->x,x_new,e->dim*sizeof(float));free(x_new);
 /* P = J P J^T + Q */ float*P_new=calloc(e->dim*e->dim,sizeof(float));
 for(int i=0;i<e->dim;i++)for(int j=0;j<e->dim;j++){float s=0;for(int k=0;k<e->dim;k++)s+=J_F[i*e->dim+k]*e->P[k*e->dim+j];P_new[i*e->dim+j]=s+Q[i*e->dim+j];}
 memcpy(e->P,P_new,e->dim*e->dim*sizeof(float));free(P_new);
 /* update step: y = z - h(x); S = J P J^T + R; K = P J^T S^-1 */ 
 float*y=malloc(z_dim*sizeof(float));for(int i=0;i<z_dim;i++)y[i]=z[i];
 for(int i=0;i<z_dim;i++)for(int j=0;j<e->dim;j++)y[i]-=J_H[i*e->dim+j]*e->x[j];
 /* for z_dim=1: simplified */ if(z_dim==1){float S=R[0];for(int i=0;i<e->dim;i++)for(int j=0;j<e->dim;j++)S+=J_H[i]*e->P[i*e->dim+j]*J_H[j];
  for(int i=0;i<e->dim;i++){float K=0;for(int j=0;j<e->dim;j++)K+=e->P[i*e->dim+j]*J_H[j];K/=S;
   e->x[i]+=K*y[0];for(int j=0;j<e->dim;j++)e->P[i*e->dim+j]-=K*J_H[j]*e->P[j*e->dim+j];}}
 free(y);
}
