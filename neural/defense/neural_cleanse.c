#include "../include/leviathan.h"
/* neural_cleanse.c — Neural Cleanse (Wang 2019).
 * Reverse-engineer potential triggers by minimizing loss toward each
 * class; trigger with smallest norm is the backdoor. */
typedef float(*loss_t)(const float*,const int*,int);
void lv_neural_cleanse_find_trigger(float*trigger,const float*mask,int n,int target_class,
                                     loss_t loss_fn,const float*x,int batch_size,int steps,float lr){
 /* gradient descent on trigger to minimize loss(x+trigger, target) */ for(int s=0;s<steps;s++){
  float h=1e-4f;float l0=loss_fn(x,0,0);
  float*grad=malloc(n*sizeof(float));
  for(int i=0;i<n;i++){float o=trigger[i];trigger[i]=o+h;grad[i]=(loss_fn(x,0,0)-l0)/h;trigger[i]=o;}
  for(int i=0;i<n;i++){trigger[i]-=lr*grad[i];if(trigger[i]<0)trigger[i]=0;if(trigger[i]>1)trigger[i]=1;}
  free(grad);
 }
}
float lv_neural_cleanse_anomaly_index(const float*norms,int n_classes){
 /* smallest norm is suspect; anomaly index = (smallest - mean)/std */ float mn=1e30f;
 for(int i=0;i<n_classes;i++)if(norms[i]<mn)mn=norms[i];
 float mean=0;for(int i=0;i<n_classes;i++)mean+=norms[i];mean/=n_classes;
 float var=0;for(int i=0;i<n_classes;i++){float d=norms[i]-mean;var+=d*d;}var/=n_classes;
 float std=sqrtf(var);return (mean-mn)/(std+1e-9f);
}
