#include "../include/leviathan.h"
/* loss.c — common loss functions with backward derivatives. */
float lv_loss_mse(const float*y,const float*t,int n){float s=0;for(int i=0;i<n;i++){float d=y[i]-t[i];s+=d*d;}return s/n;}
void lv_loss_mse_grad(const float*y,const float*t,float*g,int n){for(int i=0;i<n;i++)g[i]=2.0f*(y[i]-t[i])/n;}
float lv_loss_bce(const float*y,const float*t,int n){float s=0;for(int i=0;i<n;i++){float yi=y[i];yi=yi<1e-9f?1e-9f:yi;yi=yi>1-1e-9f?1-1e-9f:yi;s+=-t[i]*logf(yi)-(1-t[i])*logf(1-yi);}return s/n;}
void lv_loss_bce_grad(const float*y,const float*t,float*g,int n){for(int i=0;i<n;i++){float yi=y[i]<1e-9f?1e-9f:y[i];yi=yi>1-1e-9f?1-1e-9f:yi;g[i]=(yi-t[i])/(yi*(1-yi))/n;}}
float lv_loss_cce(const float*y,const float*t,int n){float s=0;for(int i=0;i<n;i++){float yi=y[i]<1e-9f?1e-9f:y[i];s+=-t[i]*logf(yi);}return s;}
void lv_loss_cce_grad(const float*y,const float*t,float*g,int n){for(int i=0;i<n;i++)g[i]=y[i]-t[i];}
float lv_loss_hinge(const float*y,const float*t,int n){float s=0;for(int i=0;i<n;i++){float m=1.0f-t[i]*y[i];s+=(m>0)?m:0;}return s/n;}
void lv_loss_hinge_grad(const float*y,const float*t,float*g,int n){for(int i=0;i<n;i++)g[i]=(1.0f-t[i]*y[i]>0)?-t[i]:0;}
float lv_loss_contrastive(const float*y0,const float*y1,int n,int sim){float s=0;
 if(sim){for(int i=0;i<n;i++){float d=y0[i]-y1[i];s+=d*d;}}
 else{for(int i=0;i<n;i++){float d=y0[i]-y1[i];float m=1.0f-d*d;s+=(m>0)?m:0;}}
 return s/n;}
