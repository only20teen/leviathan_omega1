#include "../include/leviathan.h"
/* lll_reduce.c — Lenstra-Lenstra-Lovász lattice basis reduction.
 * Produces short, nearly orthogonal basis from any given basis.
 * Foundation for breaking truncated-LFSR, low-density knapsacks, HNP. */
#define DM_LLL_DIM 4
static double dm_dot(double*a,double*b){double s=0;for(int i=0;i<DM_LLL_DIM;i++)s+=a[i]*b[i];return s;}
static void dm_proj(double B[DM_LLL_DIM][DM_LLL_DIM],double Bn[DM_LLL_DIM][DM_LLL_DIM],double mu[DM_LLL_DIM][DM_LLL_DIM]){
 for(int i=0;i<DM_LLL_DIM;i++){for(int j=0;j<DM_LLL_DIM;j++)Bn[i][j]=B[i][j];
  for(int j=0;j<i;j++){mu[i][j]=dm_dot(B[i],Bn[j])/dm_dot(Bn[j],Bn[j]);
   for(int k=0;k<DM_LLL_DIM;k++)Bn[i][k]-=mu[i][j]*Bn[j][k];}}
}
void dm_lll_reduce(double B[DM_LLL_DIM][DM_LLL_DIM]){
 double Bn[DM_LLL_DIM][DM_LLL_DIM],mu[DM_LLL_DIM][DM_LLL_DIM];dm_proj(B,Bn,mu);
 int k=1;
 while(k<DM_LLL_DIM){
  for(int j=k-1;j>=0;j--){long r=lround(mu[k][j]);if(r){for(int i=0;i<DM_LLL_DIM;i++)B[k][i]-=r*B[j][i];dm_proj(B,Bn,mu);}}
  double lhs=dm_dot(Bn[k],Bn[k]);
  double rhs=0.75*dm_dot(Bn[k-1],Bn[k-1])+mu[k][k-1]*mu[k][k-1]*dm_dot(Bn[k-1],Bn[k-1]);
  if(lhs>=rhs)k++;else{for(int i=0;i<DM_LLL_DIM;i++){double t=B[k][i];B[k][i]=B[k-1][i];B[k-1][i]=t;}dm_proj(B,Bn,mu);k=k>1?k-1:1;}
 }
}
void dm_lll_test(void){
 double B[DM_LLL_DIM][DM_LLL_DIM]={{1,1,1,0},{-2,2,0,0},{0,3,1,1},{3,0,0,2}};
 dm_lll_reduce(B);
 double l=dm_dot(B[0],B[0]);if(l>4.0)ExitProcess(1);
}
