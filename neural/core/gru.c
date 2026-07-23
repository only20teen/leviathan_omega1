#include "../include/leviathan.h"
/* gru.c — GRU cell.
 * Gates: r,z. n = tanh(W_xn x_t + r * W_hn h_{t-1}). h_t = (1-z)*h_{t-1} + z*n. */
typedef struct{int H,X,O;float*Wr,*Wz,*Wn,*W_y,*b_y;}gru_params;
void lv_gru_forward(const gru_params*p,const float*xs,int T,float*hs,float*ys){
 int H=p->H,X=p->X,O=p->O;float h[256]={0};
 for(int t=0;t<T;t++){
  for(int k=0;k<H;k++){
   float r=0,z=0,n=0;
   for(int j=0;j<X;j++){r+=p->Wr[k*X+j]*xs[t*X+j];z+=p->Wz[k*X+j]*xs[t*X+j];n+=p->Wn[k*X+j]*xs[t*X+j];}
   float hr=0,hz=0,hn=0;
   for(int j=0;j<H;j++){hr+=p->Wr[k*H+j+H*X]*h[j];hz+=p->Wz[k*H+j+H*X]*h[j];}
   r=1/(1+expf(-(r+hr)));z=1/(1+expf(-(z+hz)));
   float rn=0;for(int j=0;j<H;j++)rn+=p->Wn[k*H+j+H*X]*(r*h[j]);
   n=tanhf(n+rn);
   h[k]=(1-z)*h[k]+z*n;hs[t*H+k]=h[k];
  }
  for(int i=0;i<O;i++){float s=p->b_y[i];for(int j=0;j<H;j++)s+=p->W_y[i*H+j]*h[j];ys[t*O+i]=s;}
 }
}
