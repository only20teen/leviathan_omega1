#include "../include/leviathan.h"
/* fgsm.c — Fast Gradient Sign Method (Goodfellow 2014).
 * x' = x + eps * sign(grad_x loss(f(x), y)) */
void lv_fgsm_perturb(float*x,const float*grad,int n,float eps){
 for(int i=0;i<n;i++)x[i]+=eps*(grad[i]>=0?1.0f:-1.0f);
}
