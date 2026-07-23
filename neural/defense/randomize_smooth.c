#include "../include/leviathan.h"
/* randomize_smooth.c — randomized smoothing (Cohen 2019).
 * Add Gaussian noise at inference; majority vote → certified robustness. */
typedef int(*classify_t)(const float*);
int lv_randomized_smooth_predict(const float*x,int n,classify_t clf,int n_samples,float sigma){
 int*counts=calloc(1024,sizeof(int));
 for(int s=0;s<n_samples;s++){float*x_noisy=malloc(n*sizeof(float));
  for(int i=0;i<n;i++)x_noisy[i]=x[i]+sigma*(((float)rand()/RAND_MAX)*2-1);
  int p=clf(x_noisy);if(p>=0&&p<1024)counts[p]++;free(x_noisy);}
 int best=0;for(int i=1;i<1024;i++)if(counts[i]>counts[best])best=i;
 free(counts);return best;
}
float lv_randomized_smooth_cert_radius(int class_pred,int n_correct,int n_total,float sigma,float alpha){
 /* certified radius: R = sigma * (Phi^{-1}(p_lower) ) */ if((float)n_correct/n_total<0.5)return 0;
 float p_lower=n_correct/(float)n_total - sqrtf(1.0f/(2*n_total)*logf(1.0f/alpha));
 if(p_lower<=0.5)return 0;
 /* approx Phi^-1 via erf^-1 */ float t=sqrtf(2)*erf_inv(2*p_lower-1);
 return sigma*t;
}
static float erf_inv(float x){return 0.5f*sqrtf(M_PI)*asinf(x);} /* rough approx */
