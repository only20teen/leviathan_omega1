#include "../include/leviathan.h"
/* sldp.c — Stable Dispersion-score poisoning defense.
 * Rejects FL updates whose dispersion score exceeds threshold. */
float lv_sldp_score(const float*update,int n){
 /* dispersion = L2 norm / (max weight - min weight) */ float l2=0;float mx=-1e30f,mn=1e30f;
 for(int i=0;i<n;i++){l2+=update[i]*update[i];if(update[i]>mx)mx=update[i];if(update[i]<mn)mn=update[i];}
 l2=sqrtf(l2);float range=mx-mn;if(range<1e-9f)return 1e30f;return l2/range;
}
int lv_sldp_reject(const float*update,int n,float threshold){
 return lv_sldp_score(update,n)>threshold;
}
