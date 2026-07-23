#include "../include/leviathan.h"
/* gan.c — generator / discriminator training with GAN + WGAN-GP loss.
 * Min-max: D maximizes log(D(x)) + log(1-D(G(z))).
 * WGAN-GP: minimize EM-distance with gradient-penalty regularization. */
typedef struct{int in,out;float*W,*b;}mlp;
void lv_gan_gen_forward(const mlp*G,const float*z,float*x){for(int o=0;o<G->out;o++){float s=G->b[o];for(int i=0;i<G->in;i++)s+=G->W[o*G->in+i]*z[i];x[o]=s<0?0:s;}}
float lv_gan_disc_forward(const mlp*D,const float*x){float s=D->b[0];for(int i=0;i<D->in;i++)s+=D->W[i]*x[i];return 1.0f/(1.0f+expf(-s));}
float lv_gan_loss(const mlp*D,const float*real,const float*fake){return logf(lv_gan_disc_forward(D,real))+logf(1-lv_gan_disc_forward(D,fake));}
/* WGAN-GP gradient penalty */
float lv_wgan_gp(const mlp*D,const float*real,const float*fake,int n,float lambda){
 float*eps=malloc(n*sizeof(float));for(int i=0;i<n;i++)eps[i]=(float)rand()/RAND_MAX;
 float*interp=malloc(n*sizeof(float));for(int i=0;i<n;i++)interp[i]=eps[i]*real[i]+(1-eps[i])*fake[i];
 /* numerical gradient via finite-diff */ float*g=calloc(n,sizeof(float));float h=1e-3f;
 for(int i=0;i<n;i++){interp[i]+=h;float a=lv_gan_disc_forward(D,interp);interp[i]-=2*h;float b=lv_gan_disc_forward(D,interp);interp[i]+=h;g[i]=(a-b)/(2*h);}
 float norm=0;for(int i=0;i<n;i++)norm+=g[i]*g[i];free(g);free(eps);free(interp);
 return lambda*(sqrtf(norm)-1.0f)*(sqrtf(norm)-1.0f);
}
