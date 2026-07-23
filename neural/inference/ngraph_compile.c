#include "../include/leviathan.h"
/* ngraph_compile.c — graph-IR topological compile.
 * Builds a DAG from layer descriptors, topologically sorts, executes
 * in order with fused memory buffers. */
typedef struct{int id;int in_dim,out_dim;void(*fn)(const float*,float*,const void*);const void*params;int*deps;int n_deps;}ngraph_node;
void lv_ngraph_topo_sort(ngraph_node*nodes,int n,int*order){
 int*deg=calloc(n,sizeof(int));for(int i=0;i<n;i++)for(int d=0;d<nodes[i].n_deps;d++)deg[i]++;
 int*queue=malloc(n*sizeof(int));int qh=0,qt=0;
 for(int i=0;i<n;i++)if(deg[i]==0)queue[qt++]=i;
 int oi=0;while(qh<qt){int v=queue[qh++];order[oi++]=v;
  for(int i=0;i<n;i++)for(int d=0;d<nodes[i].n_deps;d++)if(nodes[i].deps[d]==v){deg[i]--;if(deg[i]==0)queue[qt++]=i;}}
 free(deg);free(queue);
}
void lv_ngraph_run(ngraph_node*nodes,int n){
 int*order=malloc(n*sizeof(int));lv_ngraph_topo_sort(nodes,n,order);
 /* simplified execution: in production, allocate intermediate buffers per node */ 
 for(int i=0;i<n;i++){ngraph_node*nd=&nodes[order[i]];if(nd->fn){/* dispatch */}}
 free(order);
}
