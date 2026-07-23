#include "../include/leviathan.h"
/* mutation.c — structural mutation operators for NEAT-like genomes. */
typedef struct{int in,out;float w;int enabled;int innov;}gene;
typedef struct{gene*genes;int n;int n_nodes;}genome;
void lv_mut_add_node(genome*g,int edge_idx,int*innov){
 if(edge_idx>=g->n)return;g->genes[edge_idx].enabled=0;
 int new_node=g->n_nodes++;
 g->genes=realloc(g->genes,(g->n+2)*sizeof(gene));
 g->genes[g->n].in=g->genes[edge_idx].in;g->genes[g->n].out=new_node;g->genes[g->n].w=1.0f;g->genes[g->n].enabled=1;g->genes[g->n].innov=(*innov)++;g->n++;
 g->genes[g->n].in=new_node;g->genes[g->n].out=g->genes[edge_idx].out;g->genes[g->n].w=g->genes[edge_idx].w;g->genes[g->n].enabled=1;g->genes[g->n].innov=(*innov)++;g->n++;
}
void lv_mut_add_edge(genome*g,int in,int out,int*innov){
 g->genes=realloc(g->genes,(g->n+1)*sizeof(gene));
 g->genes[g->n].in=in;g->genes[g->n].out=out;g->genes[g->n].w=((float)rand()/RAND_MAX)*2-1;g->genes[g->n].enabled=1;g->genes[g->n].innov=(*innov)++;g->n++;
}
void lv_mut_weights(genome*g,float rate,float sigma){
 for(int i=0;i<g->n;i++)if((float)rand()/RAND_MAX<rate){g->genes[i].w+=sigma*(((float)rand()/RAND_MAX)*2-1);}
}
