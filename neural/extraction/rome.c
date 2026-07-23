#include "../include/leviathan.h"
/* rome.c — Row-Mining-Extraction (data-free model stealing).
 * Synthesizes training data by mining rows of the victim's Jacobian. */
typedef void(*jacobian_t)(const float*,int,float*);
void lv_rome_synthesize(float*x_out,int n,jacobian_t jac,const float*x_seed){
 /* gradient ascent on victim entropy to find hard samples */
 float*grad=malloc(n*sizeof(float));memcpy(x_out,x_seed,n*sizeof(float));
 for(int iter=0;iter<50;iter++){
  jac(x_out,n,grad);
  float norm=0;for(int i=0;i<n;i++)norm+=grad[i]*grad[i];norm=sqrtf(norm)+1e-9f;
  for(int i=0;i<n;i++){x_out[i]+=0.01f*grad[i]/norm;if(x_out[i]<0)x_out[i]=0;if(x_out[i]>1)x_out[i]=1;}
 }
 free(grad);
}
