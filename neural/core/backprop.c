#include "../include/leviathan.h"
/* backprop.c — reverse-mode autodiff over the layer graph.
 * Each layer holds forward activation and weights; backprop walks the
 * graph backward and accumulates gradients in shared buffers. */
typedef struct lv_layer{int in_dim,out_dim;float*W,*b,*a,*gW,*gb,*gx;
 void(*act)(float*,int);float(*dact)(float);
 struct lv_layer*prev;}lv_layer;
void lv_backprop_layer(lv_layer*L,const float*dA){
 L->gb=calloc(L->out_dim,sizeof(float));
 L->gW=calloc(L->in_dim*L->out_dim,sizeof(float));
 L->gx=calloc(L->in_dim,sizeof(float));
 /* dAct = dA * dact(a) */
 float*dAct=malloc(L->out_dim*sizeof(float));
 for(int o=0;o<L->out_dim;o++)dAct[o]=dA[o]*L->dact(L->a[o]);
 /* accumulate grads given forward input stored in L->prev->a (the prior activation) */
 float*input=L->prev?L->prev->a:0;
 /* when no prev, caller passes input separately */
 if(!input){free(dAct);return;}
 for(int o=0;o<L->out_dim;o++){L->gb[o]+=dAct[o];for(int i=0;i<L->in_dim;i++){L->gW[o*L->in_dim+i]+=dAct[o]*input[i];L->gx[i]+=L->W[o*L->in_dim+i]*dAct[o];}}
 free(dAct);
}
void lv_backprop_run(lv_layer**stack,int depth,const float*target,float*input){
 /* walk forward to cache activations */
 float*x=input;
 for(int d=0;d<depth;d++){lv_layer*L=stack[d];
  for(int o=0;o<L->out_dim;o++){float s=L->b[o];for(int i=0;i<L->in_dim;i++)s+=L->W[o*L->in_dim+i]*x[i];L->a[o]=s;}
  L->act(L->a,L->out_dim);x=L->a;}
 /* walk backward */
 float*dA=malloc(stack[depth-1]->out_dim*sizeof(float));
 for(int o=0;o<stack[depth-1]->out_dim;o++)dA[o]=x[o]-target[o];
 for(int d=depth-1;d>=0;d--){lv_backprop_layer(stack[d],dA);if(d>0)memcpy(dA,stack[d]->gx,stack[d]->in_dim*sizeof(float));}
 free(dA);
}
