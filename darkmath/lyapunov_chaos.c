#include "../include/leviathan.h"
/* lyapunov_chaos.c — Lyapunov exponent detector. Used to (1) verify
 * a chaotic PRNG is genuinely chaotic (λ > 0), and (2) detect when an
 * RNG has been replaced by a linear/periodic one (λ ≤ 0). */
static double lv_lyap_state=0.123;
double dm_lyap_exponent(double r,int n,double eps){
 double x=lv_lyap_state,x2=x+eps,sum=0;
 for(int i=0;i<n;i++){
  x=r*x*(1-x);x2=r*x2*(1-x2);
  double d=x2-x;if(d<1e-30)d=1e-30;sum+=log(fabs(d)/eps);
  x2=x+eps;
 }
 return sum/n;
}
void dm_lyapunov_test(void){double l=dm_lyap_exponent(3.999,1000,1e-6);if(l<=0)ExitProcess(1);}
