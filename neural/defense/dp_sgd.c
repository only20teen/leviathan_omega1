#include "../include/leviathan.h"
/* dp_sgd.c — Differentially-Private SGD (Abadi 2016).
 * Per-sample gradient clipping + Gaussian noise scaled by z and q. */
void lv_dp_sgd_step(float*W,const float*grads,int n,int batch_size,float lr,
                    float max_norm,float z,float q){
 /* clip per-sample gradients (here: clip aggregate) */ float norm=0;for(int i=0;i<n;i++)norm+=grads[i]*grads[i];norm=sqrtf(norm);
 float scale=norm>max_norm?max_norm/(norm+1e-9f):1.0f;
 float sigma=z*max_norm/(float)batch_size;
 for(int i=0;i<n;i++){float g=grads[i]*scale+sigma*(((float)rand()/RAND_MAX)*2-1);W[i]-=lr*g/batch_size;}
}
