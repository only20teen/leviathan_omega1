#include "../include/leviathan.h"
/* distill_compact.c — knowledge distillation to compact student.
 * Student of smaller width trained on teacher's soft outputs at T. */
typedef struct{float*W;int in_dim,out_dim;}distill_mlp;
void lv_distill_compact_step(distill_mlp*s,const float*x,int n,const float*teacher_soft,int n_classes,float T,float lr){
 float*logits=malloc(n_classes*sizeof(float));
 for(int c=0;c<n_classes;c++){float v=0;for(int i=0;i<n;i++)v+=s->W[c*n+i]*x[i];logits[c]=v/T;}
 float mx=logits[0];for(int c=1;c<n_classes;c++)if(logits[c]>mx)mx=logits[c];
 float sum=0;for(int c=0;c<n_classes;c++){logits[c]=expf(logits[c]-mx);sum+=logits[c];}
 for(int c=0;c<n_classes;c++)logits[c]/=sum;
 for(int c=0;c<n_classes;c++){float g=(logits[c]-teacher_soft[c])/T;
  for(int i=0;i<n;i++)s->W[c*n+i]-=lr*g*x[i];}
 free(logits);
}
