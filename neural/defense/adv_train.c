#include "../include/leviathan.h"
/* adv_train.c — adversarial training loop.
 * Generates PGD adversarial examples per batch and trains on them. */
extern void lv_pgd_perturb(float*,const float*,const float*,int,float,float,int);
void lv_adv_train_step(float*W,const float*x,const float*grad,const float*target,int n,float lr,
                       float eps,float alpha,int steps){
 float*x_adv=malloc(n*sizeof(float));memcpy(x_adv,x,n*sizeof(float));
 lv_pgd_perturb(x_adv,x,grad,n,eps,alpha,steps);
 /* train on x_adv using same gradients (simplified) */ for(int i=0;i<n;i++)W[i]-=lr*(x_adv[i]-target[i]);
 free(x_adv);
}
