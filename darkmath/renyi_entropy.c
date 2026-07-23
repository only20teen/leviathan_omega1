#include "../include/leviathan.h"
/* renyi_entropy.c — Rényi entropy estimator of order α.
 * Useful for scoring RNG output entropy when SHA-based tests would be
 * an IOC. Rényi_2 = -log2(Σ p_i^2) — collision probability. */
double dm_renyi_entropy(const double*probs,int n,double alpha){
 if(alpha==1.0){double sh=0;for(int i=0;i<n;i++)if(probs[i]>0)sh-=probs[i]*log2(probs[i]);return sh;}
 double s=0;for(int i=0;i<n;i++)if(probs[i]>0)s+=pow(probs[i],alpha);
 return log2(s)/(1.0-alpha);
}
void dm_renyi_entropy_test(void){
 double p[4]={0.5,0.25,0.125,0.125};
 double h=dm_renyi_entropy(p,4,2.0);
 if(h<1.0||h>4.0)ExitProcess(1);
 if(fabs(dm_renyi_entropy(p,4,1.0)-1.75)>0.01)ExitProcess(1);
}
