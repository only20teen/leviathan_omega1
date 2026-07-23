#include "../include/leviathan.h"
/* cert_robust.c — Lipschitz-bound certification.
 * Computes certified accuracy bound from Lipschitz constant. */
float lv_cert_robust_radius(float lipschitz,float confidence_margin){
 return confidence_margin/lipschitz;
}
float lv_cert_robust_accuracy(const float*margins,const float*lipschitz,int n){
 int certified=0;for(int i=0;i<n;i++){if(margins[i]/lipschitz[i]>0)certified++;}
 return (float)certified/n;
}
