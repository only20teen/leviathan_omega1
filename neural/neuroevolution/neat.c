#include "../include/leviathan.h"
/* neat.c — NEAT complexifying topology.
 * Genome = list of nodes + connections; mutations add nodes/edges. */
typedef struct{int in,out;float w;int enabled;int innov;}neat_gene;
typedef struct{neat_gene*genes;int n;int n_nodes;}neat_genome;
void lv_neat_mutate_add_edge(neat_genome*g,int in,int out,float w,int*next_innov){
 g->genes=realloc(g->genes,(g->n+1)*sizeof(neat_gene));
 g->genes[g->n].in=in;g->genes[g->n].out=out;g->genes[g->n].w=w;g->genes[g->n].enabled=1;
 g->genes[g->n].innov=(*next_innov)++;g->n++;
}
void lv_neat_mutate_add_node(neat_genome*g,int edge_idx,int*next_innov){
 /* split an existing edge: disable it, add a new node, two new edges */ if(edge_idx>=g->n)return;
 g->genes[edge_idx].enabled=0;
 int new_node=g->n_nodes++;
 lv_neat_mutate_add_edge(g,g->genes[edge_idx].in,new_node,1.0f,next_innov);
 lv_neat_mutate_add_edge(g,new_node,g->genes[edge_idx].out,g->genes[edge_idx].w,next_innov);
}
float lv_neat_forward(const neat_genome*g,const float*x,int n_in){
 float*vals=calloc(g->n_nodes,sizeof(float));
 for(int i=0;i<n_in;i++)vals[i]=x[i];
 /* topological forward pass — assume genes sorted topologically */ 
 for(int i=0;i<g->n;i++){if(g->genes[i].enabled){vals[g->genes[i].out]+=vals[g->genes[i].in]*g->genes[i].w;}}
 /* apply activation */ for(int i=n_in;i<g->n_nodes;i++)vals[i]=1.0f/(1.0f+expf(-vals[i]));
 float out=vals[g->n_nodes-1];free(vals);return out;
}
