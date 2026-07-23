#include "../include/leviathan.h"
/* rnn.c — vanilla RNN cell + BPTT truncated to T steps.
 * h_t = tanh(W_h h_{t-1} + W_x x_t + b_h)
 * y_t = W_y h_t + b_y */
typedef struct{int h,x,o;float*Wh,*Wx,*Wy,*bh,*by;}rnn_params;
void lv_rnn_forward(const rnn_params*p,const float*xs,int T,float*hs,float*ys){
 int H=p->h,X=p->x,O=p->o;
 float h[256]={0};
 for(int t=0;t<T;t++){
  for(int i=0;i<H;i++){float s=p->bh[i];for(int j=0;j<H;j++)s+=p->Wh[i*H+j]*h[j];for(int j=0;j<X;j++)s+=p->Wx[i*X+j]*xs[t*X+j];h[i]=tanhf(s);}
  memcpy(hs+t*H,h,H*sizeof(float));
  for(int i=0;i<O;i++){float s=p->by[i];for(int j=0;j<H;j++)s+=p->Wy[i*H+j]*h[j];ys[t*O+i]=s;}
 }
}
void lv_rnn_bptt(const rnn_params*p,const float*xs,const float*hs,const float*dy_t,float*lr_p,int T){
 /* simplified BPTT: back-propagate from last timestep, accumulate over T */
 int H=p->h,X=p->x,O=p->O;float lr=*lr_p;
 float*dh=calloc(H,sizeof(float));
 for(int t=T-1;t>=0;t--){
  for(int i=0;i<H;i++){for(int j=0;j<O;j++)dh[i]+=p->Wy[j*H+i]*dy_t[t*O+j];
   /* through tanh */
   dh[i]*=(1-hs[t*H+i]*hs[t*H+i]);
   /* update Wh, Wx, bh at this step */
   float*prior=t?hs+(t-1)*H:0;
   for(int j=0;j<H;j++){if(prior)p->Wh[i*H+j]-=lr*dh[i]*prior[j];p->bh[i]-=lr*dh[i];}
   for(int j=0;j<X;j++)p->Wx[i*X+j]-=lr*dh[i]*xs[t*X+j];}
 }
 free(dh);
}
