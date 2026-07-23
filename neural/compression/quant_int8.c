#include "../include/leviathan.h"
/* quant_int8.c — post-training int8 quantization.
 * Symmetric quantization: q = round(w / scale), scale = max(|w|) / 127. */
typedef struct{float scale;int zero_point;}quant_params;
quant_params lv_quant_symmetric(const float*weights,int n){
 float mx=0;for(int i=0;i<n;i++){float a=fabsf(weights[i]);if(a>mx)mx=a;}
 quant_params p;p.scale=mx/127.0f;p.zero_point=0;return p;
}
void lv_quant_int8(const float*weights,i8*out,int n,const quant_params*p){
 for(int i=0;i<n;i++){int q=(int)roundf(weights[i]/p->scale);if(q>127)q=127;if(q<-128)q=-128;out[i]=(i8)q;}
}
void lv_dequant_int8(const i8*quant,float*out,int n,const quant_params*p){
 for(int i=0;i<n;i++)out[i]=quant[i]*p->scale;
}
