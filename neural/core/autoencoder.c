#include "../include/leviathan.h"
/* autoencoder.c — encoder/decoder for dimensionality reduction or stego.
 * Variational variant: encoder outputs (mu,logvar), reparameterize. */
typedef struct{int in,hidden;float*We,*be,*Wd,*bd;}ae_params;
void lv_ae_encode(const ae_params*p,const float*x,float*z){for(int o=0;o<p->hidden;o++){float s=p->be[o];for(int i=0;i<p->in;i++)s+=p->We[o*p->in+i]*x[i];z[o]=s<0?0:s;}}
void lv_ae_decode(const ae_params*p,const float*z,float*y){for(int o=0;o<p->in;o++){float s=p->bd[o];for(int i=0;i<p->hidden;i++)s+=p->Wd[o*p->hidden+i]*z[i];y[o]=s;}}
/* variational: mu,logvar = encode(x); z = mu + sigma * eps */
void lv_vae_reparam(const float*mu,const float*logvar,float*z,int n){
 for(int i=0;i<n;i++){float sigma=expf(0.5f*logvar[i]);float eps=((float)rand()/RAND_MAX)*2.0f-1.0f;z[i]=mu[i]+sigma*eps;}
}
/* denoising: corrupt input then encode — learn robust features */
void lv_ae_add_noise(float*x,int n,float p){for(int i=0;i<n;i++)if((float)rand()/RAND_MAX<p)x[i]=0;}
