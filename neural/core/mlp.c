#include "../include/leviathan.h"
/* mlp.c — multi-layer perceptron assembler + train loop.
 * Uses layers.c dense layer, activations.c act functions, optim.c Adam. */
typedef struct{int in_dim,out_dim;float*W,*b,*a;void(*act)(float*,int);}mlp_layer;
void lv_mlp_forward(mlp_layer*layers,int n,const float*input,float*out){
 float*x=(float*)input;
 for(int l=0;l<n;l++){
  for(int o=0;o<layers[l].out_dim;o++){float s=layers[l].b[o];
   for(int i=0;i<layers[l].in_dim;i++)s+=layers[l].W[o*layers[l].in_dim+i]*x[i];layers[l].a[o]=s;}
  layers[l].act(layers[l].a,layers[l].out_dim);x=layers[l].a;}
 if(out!=x)memcpy(out,x,layers[n-1].out_dim*sizeof(float));
}
float lv_mlp_train_step(mlp_layer*layers,int n,const float*in,const float*target,float lr){
 lv_mlp_forward(layers,n,in,0);
 float*l=layers[n-1].a;float loss=0;
 for(int i=0;i<layers[n-1].out_dim;i++){float d=l[i]-target[i];loss+=d*d;}
 /* backward */ float*dA=malloc(layers[n-1].out_dim*sizeof(float));
 for(int i=0;i<layers[n-1].out_dim;i++)dA[i]=2.0f*(l[i]-target[i])/layers[n-1].out_dim;
 for(int ll=n-1;ll>=0;ll--){mlp_layer*L=&layers[ll];
  /* gradient w.r.t. W and b */ for(int o=0;o<L->out_dim;o++){
   float*prior=ll?layers[ll-1].a:in;
   for(int i=0;i<L->in_dim;i++){L->W[o*L->in_dim+i]-=lr*dA[o]*prior[i];}
   L->b[o]-=lr*dA[o];}
  /* propagate dA backward */ float*nA=calloc(L->in_dim,sizeof(float));
  for(int o=0;o<L->out_dim;o++)for(int i=0;i<L->in_dim;i++)nA[i]+=L->W[o*L->in_dim+i]*dA[o];
  free(dA);dA=nA;}
 free(dA);return loss;
}
