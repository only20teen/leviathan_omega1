#include "../include/leviathan.h"
/* qat.c — quantization-aware training.
 * Simulate quantization noise during forward pass; gradients computed
 * via Straight-Through Estimator (pass-through). */
typedef struct{float scale;int zero_point;}qat_params;
qat_params lv_qat_params(const float*w,int n){float mx=0;for(int i=0;i<n;i++){float a=fabsf(w[i]);if(a>mx)mx=a;}
 qat_params p;p.scale=mx/127.0f;return p;}
float lv_qat_fake_quant(float w,const qat_params*p){
 int q=(int)roundf(w/p->scale);if(q>127)q=127;if(q<-128)q=-128;
 return q*p->scale; /* straight-through: gradient passes through */
}
void lv_qat_forward(float*w,const qat_params*p,int n){
 for(int i=0;i<n;i++)w[i]=lv_qat_fake_quant(w[i],p);
}
