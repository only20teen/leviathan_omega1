#include "../include/leviathan.h"
/* activations.c — vectorized activation + derivative in-place. */
void lv_act_relu(float*x,int n){for(int i=0;i<n;i++)if(x[i]<0)x[i]=0;}
void lv_act_lrelu(float*x,int n,float a){for(int i=0;i<n;i++)if(x[i]<0)x[i]*=a;}
void lv_act_sigmoid(float*x,int n){for(int i=0;i<n;i++)x[i]=1.0f/(1.0f+expf(-x[i]));}
void lv_act_tanh(float*x,int n){for(int i=0;i<n;i++)x[i]=tanhf(x[i]);}
void lv_act_gelu(float*x,int n){for(int i=0;i<n;i++)x[i]=0.5f*x[i]*(1.0f+tanhf(0.7978845608f*(x[i]+0.044715f*x[i]*x[i]*x[i])));}
void lv_act_swish(float*x,int n,float b){for(int i=0;i<n;i++)x[i]=x[i]/(1.0f+expf(-b*x[i]));}
void lv_act_softmax(float*x,int n){float m=x[0];for(int i=1;i<n;i++)if(x[i]>m)m=x[i];
 float s=0;for(int i=0;i<n;i++){x[i]=expf(x[i]-m);s+=x[i];}for(int i=0;i<n;i++)x[i]/=s;}
/* derivatives given the post-activation value (backprop-friendly) */
float lv_drelu(float y){return y>0?1.0f:0.0f;}
float lv_dsigmoid(float y){return y*(1.0f-y);}
float lv_dtanh(float y){return 1.0f-y*y;}
