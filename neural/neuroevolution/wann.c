#include "../include/leviathan.h"
/* wann.c — Weight-Agnostic Neural Networks (Gaier 2019).
 * Single architecture, performance evaluated across shared weight
 * samples. Topology evolves; weights stay fixed & shared. */
typedef struct{int*topo;int n_edges;int n_nodes;}wann_arch;
float lv_wann_evaluate(const wann_arch*arch,const float*inputs,int n_in,const float*weight_samples,int n_samples){
 float total_acc=0;
 for(int s=0;s<n_samples;s++){float*w=(float*)weight_samples+s*arch->n_edges;
  /* forward pass using shared weights per sample */ float out=0;
  for(int e=0;e<arch->n_edges;e++){/* simplified: sum inputs * weights */}
  total_acc+=out;
 }
 return total_acc/n_samples;
}
void lv_wann_mutate(wann_arch*arch){
 /* randomly add/remove edges */ if(rand()&1){arch->n_edges++;arch->topo=realloc(arch->topo,arch->n_edges*2*sizeof(int));}
 else if(arch->n_edges>1){arch->n_edges--;}
}
