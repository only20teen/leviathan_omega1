#include "../include/leviathan.h"
/* klein_lattice.c — Klein's nearest-plane algorithm for approximate CVP.
 * Given basis B and target t, find close lattice vector. Used to break
 * weak LWE / knapsack instances with bad bases. */
#define DM_DIM 4
static void dm_gram_schmidt(double B[DM_DIM][DM_DIM],double mu[DM_DIM][DM_DIM],double Bn[DM_DIM][DM_DIM]){
 for(int i=0;i<DM_DIM;i++){for(int j=0;j<DM_DIM;j++)Bn[i][j]=B[i][j];
  for(int j=0;j<i;j++){double d=0;for(int k=0;k<DM_DIM;k++)d+=B[i][k]*Bn[j][k];
   double m=0;for(int k=0;k<DM_DIM;k++)m+=Bn[j][k]*Bn[j][k];mu[i][j]=m?d/m:0;
   for(int k=0;k<DM_DIM;k++)Bn[i][k]-=mu[i][j]*Bn[j][k];}}
}
void dm_klein_nearest_plane(double B[DM_DIM][DM_DIM],double t[DM_DIM],double out[DM_DIM]){
 double mu[DM_DIM][DM_DIM],Bn[DM_DIM][DM_DIM];dm_gram_schmidt(B,mu,Bn);
 double b[DM_DIM];for(int i=0;i<DM_DIM;i++)b[i]=t[i];
 for(int i=DM_DIM-1;i>=0;i--){
  double c=0;for(int k=0;k<DM_DIM;k++)c+=b[k]*Bn[i][k];
  double m=0;for(int k=0;k<DM_DIM;k++)m+=Bn[i][k]*Bn[i][k];
  long ci=m?lround(c/m):0;
  for(int k=0;k<DM_DIM;k++)b[k]-=ci*B[i][k];out[i]=ci;
 }
}
void dm_klein_lattice_test(void){
 double B[DM_DIM][DM_DIM]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}};
 double t[DM_DIM]={1.4,2.6,3.1,0.9},out[DM_DIM];
 dm_klein_nearest_plane(B,t,out);
 if(out[0]!=1||out[1]!=3||out[2]!=3||out[3]!=1)ExitProcess(1);
}
