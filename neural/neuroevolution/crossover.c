#include "../include/leviathan.h"
/* crossover.c — NEAT crossover operator.
 * Aligns genes by innovation number, inherits matching randomly,
 * disjoint/excess from fitter parent. */
typedef struct{int in,out;float w;int enabled;int innov;}gene;
void lv_neat_crossover(const gene*dom,const gene*rec,int n_dom,int n_rec,gene*out,int*n_out){
 int i=0,j=0;*n_out=0;
 while(i<n_dom&&j<n_rec){
  if(dom[i].innov==rec[j].innov){out[*n_out]=((rand()&1)?dom[i]:rec[j]);(*n_out)++;i++;j++;}
  else if(dom[i].innov<rec[j].innov){out[*n_out]=dom[i];(*n_out)++;i++;}else j++;
 }
 while(i<n_dom){out[*n_out]=dom[i];(*n_out)++;i++;}
}
