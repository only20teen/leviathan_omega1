#include "../include/leviathan.h"
/* auto_attack.c — ensemble auto-attack harness (Croce 2020).
 * Runs FGSM → PGD → DeepFool → CW in sequence, stops on first success. */
extern void lv_fgsm_perturb(float*,const float*,int,float);
extern void lv_pgd_perturb(float*,const float*,const float*,int,float,float,int);
extern void lv_deepfool_perturb(float*,const float*,const float*,int,int,int);
extern void lv_cw_perturb(float*,const float*,const float*,const float*,int,int,float,float);
typedef int(*oracle_t)(const float*,int);
int lv_auto_attack(float*x,const float*x_orig,const float*grad,const float*logits,
                   int n,int n_classes,int target,oracle_t oracle){
 float*work=malloc(n*sizeof(float));memcpy(work,x,n*sizeof(float));
 lv_fgsm_perturb(work,grad,n,0.05f);if(oracle(work,target)){memcpy(x,work,n*sizeof(float));free(work);return 1;}
 memcpy(work,x,n*sizeof(float));
 lv_pgd_perturb(work,x_orig,grad,n,0.1f,0.01f,40);
 if(oracle(work,target)){memcpy(x,work,n*sizeof(float));free(work);return 2;}
 memcpy(work,x,n*sizeof(float));
 lv_deepfool_perturb(work,grad,logits,n_classes,n,target);
 if(oracle(work,target)){memcpy(x,work,n*sizeof(float));free(work);return 3;}
 memcpy(work,x,n*sizeof(float));
 lv_cw_perturb(work,x_orig,grad,logits,n,target,1.0f,0.01f);
 if(oracle(work,target)){memcpy(x,work,n*sizeof(float));free(work);return 4;}
 free(work);return 0;
}
