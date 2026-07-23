#include "../include/leviathan.h"
/* diffusion.c — DDPM noise schedule + reverse-process sampler.
 * Forward: x_t = sqrt(a_t) x_0 + sqrt(1-a_t) eps. Reverse: epsilon prediction. */
typedef struct{int T;float*ab,*acb;}ddpm_sched;
void lv_ddpm_sched(ddpm_sched*s,int T){s->T=T;s->ab=malloc(T*sizeof(float));s->acb=malloc(T*sizeof(float));
 float beta=0.02f,cum=1.0f;
 for(int t=0;t<T;t++){float a=1-beta;s->ab[t]=cum*a;cum=s->ab[t];s->acb[t]=sqrtf(1-cum);}
}
void lv_ddpm_forward(const ddpm_sched*s,const float*x0,float*out,int n,int t){
 float ab=s->ab[t],acb=s->acb[t];
 for(int i=0;i<n;i++){float eps=((float)rand()/RAND_MAX)*2-1;out[i]=sqrtf(ab)*x0[i]+acb*eps;}
}
/* reverse step: x_{t-1} = 1/sqrt(a_t) * (x_t - (1-a_t)/sqrt(1-ab_t) * eps_pred(x_t,t)) + sigma * z */
void lv_ddpm_reverse_step(const ddpm_sched*s,float*x,const float*eps_pred,int n,int t){
 float ab=s->ab[t],acb=s->acb[t];float beta=0.02f;
 float mean_scale=1.0f/sqrtf(ab);
 float noise_scale=(1-ab)/(acb);
 float sigma=sqrtf(beta);
 for(int i=0;i<n;i++){float z=((float)rand()/RAND_MAX)*2-1;x[i]=mean_scale*(x[i]-noise_scale*eps_pred[i])+sigma*z;}
}
