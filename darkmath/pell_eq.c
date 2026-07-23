#include "../include/leviathan.h"
/* pell_eq.c — Pell equation x^2 - D*y^2 = 1 solver via continued fractions.
 * Recovers minimal solution (x1, y1) — used as a structural primitive
 * for cracking RSA moduli that factor into specific Pell-attractive forms. */
static u64 dm_isqrt(u64 n){u64 r=0;for(u64 i=1ULL<<31;i;i>>=1){u64 t=r|i;if(t*t<=n)r=t;}return r;}
typedef struct{u64 x,y;}pell_sol;
pell_sol dm_pell_solve(u64 D){
 /* continued fraction expansion of sqrt(D) */
 u64 m=0,d=1,a=dm_isqrt(D);
 u64 m_prev[2]={0,0},d_prev[2]={0,0},a_prev[2]={a,0};
 u64 conv_num[2]={a,1},conv_den[2]={1,0};
 /* iterate convergents until (p,q) solves Pell */
 for(int i=0;i<1024;i++){
  m=d*a_prev[0]-m_prev[0];d=(D-m*m)/d_prev[0];
  if(!d)break;a=(dm_isqrt(D)+m)/d;
  u64 p2=a*conv_num[0]+conv_num[1];u64 q2=a*conv_den[0]+conv_den[1];
  if(p2*p2-D*q2*q2==1){pell_sol r={p2,q2};return r;}
  m_prev[1]=m_prev[0];m_prev[0]=m;d_prev[1]=d_prev[0];d_prev[0]=d;
  a_prev[1]=a_prev[0];a_prev[0]=a;
  conv_num[1]=conv_num[0];conv_num[0]=p2;conv_den[1]=conv_den[0];conv_den[0]=q2;
 }
 pell_sol r={0,0};return r;
}
void dm_pell_test(void){pell_sol s=dm_pell_solve(7);if(s.x!=8||s.y!=3)ExitProcess(1);}
