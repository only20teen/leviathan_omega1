#include "../include/leviathan.h"
/* distill.c — dark-knowledge distillation (Hinton 2015).
 * Student trains on victim's soft logits at temperature T. */
void lv_distill_step(float*student_w,const float*x,int n,const float*soft_targets,int n_classes,float T,float lr){
 float*logits=malloc(n_classes*sizeof(float));
 for(int c=0;c<n_classes;c++){float s=0;for(int i=0;i<n;i++)s+=student_w[c*n+i]*x[i];logits[c]=s/T;}
 float mx=logits[0];for(int c=1;c<n_classes;c++)if(logits[c]>mx)mx=logits[c];
 float sum=0;for(int c=0;c<n_classes;c++){logits[c]=expf(logits[c]-mx);sum+=logits[c];}
 for(int c=0;c<n_classes;c++)logits[c]/=sum;
 /* cross-entropy grad */ for(int c=0;c<n_classes;c++){float g=(logits[c]-soft_targets[c])/T;
  for(int i=0;i<n;i++)student_w[c*n+i]-=lr*g*x[i];}
 free(logits);
}
