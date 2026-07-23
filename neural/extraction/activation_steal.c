#include "../include/leviathan.h"
/* activation_steal.c — activation-thief via cache timing (Jagieło 2016).
 * Probes intermediate activations via cache occupancy → recovers layer
 * outputs, then trains surrogate with matching activation vectors. */
typedef void(*probe_t)(int layer_idx,float*buf,int n);
void lv_activation_steal(probe_t probe,surr_mlp*s,const float*x,int n,int target_layer,float lr){
 float*stolen=calloc(n,sizeof(float));probe(target_layer,stolen,n);
 /* train s to match stolen activation at this layer */ 
 for(int c=0;c<s->out_dim;c++){float v=0;for(int i=0;i<n;i++)v+=s->W[c*n+i]*x[i];float g=v-stolen[c];
  for(int i=0;i<n;i++)s->W[c*n+i]-=lr*g*x[i];}
 free(stolen);
}
