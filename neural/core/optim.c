#include "../include/leviathan.h"
/* optim.c — gradient-based optimizers. Each tracks its own per-param state. */
typedef struct{float m,v;int t;}adam_state;
void lv_opt_sgd(float*W,const float*gW,float lr,int n){for(int i=0;i<n;i++)W[i]-=lr*gW[i];}
void lv_opt_momentum(float*W,const float*gW,float*state,float lr,float mu,int n){for(int i=0;i<n;i++){state[i]=mu*state[i]-lr*gW[i];W[i]+=state[i];}}
void lv_opt_rmsprop(float*W,const float*gW,float*state,float lr,float rho,float eps,int n){for(int i=0;i<n;i++){state[i]=rho*state[i]+(1-rho)*gW[i]*gW[i];W[i]-=lr*gW[i]/(sqrtf(state[i])+eps);}}
void lv_opt_adam(float*W,const float*gW,adam_state*st,float lr,float b1,float b2,float eps,int n){
 for(int i=0;i<n;i++){st[i].t++;st[i].m=b1*st[i].m+(1-b1)*gW[i];st[i].v=b2*st[i].v+(1-b2)*gW[i]*gW[i];
  float mh=st[i].m/(1-powf(b1,(float)st[i].t));float vh=st[i].v/(1-powf(b2,(float)st[i].t));
  W[i]-=lr*mh/(sqrtf(vh)+eps);}}
void lv_opt_adamw(float*W,const float*gW,adam_state*st,float lr,float b1,float b2,float eps,float wd,int n){
 for(int i=0;i<n;i++){st[i].t++;st[i].m=b1*st[i].m+(1-b1)*gW[i];st[i].v=b2*st[i].v+(1-b2)*gW[i]*gW[i];
  float mh=st[i].m/(1-powf(b1,(float)st[i].t));float vh=st[i].v/(1-powf(b2,(float)st[i].t));
  W[i]-=lr*(mh/(sqrtf(vh)+eps)+wd*W[i]);}}
void lv_opt_lamb(float*W,const float*gW,adam_state*st,float lr,float b1,float b2,float eps,float wd,int n){
 for(int i=0;i<n;i++){st[i].t++;st[i].m=b1*st[i].m+(1-b1)*gW[i];st[i].v=b2*st[i].v+(1-b2)*gW[i]*gW[i];
  float mh=st[i].m/(1-powf(b1,(float)st[i].t));float vh=st[i].v/(1-powf(b2,(float)st[i].t));
  float r=sqrtf(mh*mh+wd*wd*W[i]*W[i])+1e-9f;W[i]-=lr*r*mh/(sqrtf(vh)+eps)/r;}}
