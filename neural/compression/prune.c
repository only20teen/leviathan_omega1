#include "../include/leviathan.h"
/* prune.c — magnitude + structured pruning.
 * Zeroes weights below threshold (unstructured) or removes entire
 * channels based on L1-norm sum (structured). */
void lv_prune_unstructured(float*weights,int n,float threshold){
 for(int i=0;i<n;i++)if(fabsf(weights[i])<threshold)weights[i]=0;
}
void lv_prune_structured(float*weights,int rows,int cols,float threshold){
 /* prune entire rows (filters) with low L1 norm */ for(int r=0;r<rows;r++){
  float l1=0;for(int c=0;c<cols;c++)l1+=fabsf(weights[r*cols+c]);
  if(l1<threshold)for(int c=0;c<cols;c++)weights[r*cols+c]=0;
 }
}
