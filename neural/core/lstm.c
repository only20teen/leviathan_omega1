#include "../include/leviathan.h"
/* lstm.c — LSTM cell + BPTT.
 * Gates: i,f,g,o. c_t = f * c_{t-1} + i * g. h_t = o * tanh(c_t). */
typedef struct{int H,X,O;float*Wi,*Wf,*Wg,*Wo,*bx,*bh;float*W_y,*b_y;}lstm_params;
void lv_lstm_forward(const lstm_params*p,const float*xs,int T,float*hs,float*cs,float*ys){
 int H=p->H,X=p->X,O=p->O;
 float h[256]={0},c[256]={0};
 for(int t=0;t<T;t++){
  for(int k=0;k<H;k++){
   float xi=0,xf=0,xg=0,xo=0;
   for(int j=0;j<X;j++){xi+=p->Wi[k*X+j]*xs[t*X+j];xf+=p->Wf[k*X+j]*xs[t*X+j];xg+=p->Wg[k*X+j]*xs[t*X+j];xo+=p->Wo[k*X+j]*xs[t*X+j];}
   float hi=0,hf=0,hg=0,ho=0;
   for(int j=0;j<H;j++){hi+=p->Wi[k*H+j+H*X]*h[j];hf+=p->Wf[k*H+j+H*X]*h[j];hg+=p->Wg[k*H+j+H*X]*h[j];ho+=p->Wo[k*H+j+H*X]*h[j];}
   float ig=1/(1+expf(-(xi+hi+p->bx[k]*0+p->bh[k])));float fg=1/(1+expf(-(xf+hf)));
   float gg=tanhf(xg+hg);float og=1/(1+expf(-(xo+ho)));
   c[k]=fg*c[k]+ig*gg;h[k]=og*tanhf(c[k]);
   cs[t*H+k]=c[k];hs[t*H+k]=h[k];
  }
  for(int i=0;i<O;i++){float s=p->b_y[i];for(int j=0;j<H;j++)s+=p->W_y[i*H+j]*h[j];ys[t*O+i]=s;}
 }
}
