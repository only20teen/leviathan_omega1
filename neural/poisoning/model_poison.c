#include "../include/leviathan.h"
/* model_poison.c — Byzantine-robust FL poisoning (scaling attack, Krum-bypass).
 * Multiplies local update by scaling factor γ so it dominates aggregation. */
void lv_model_poison_scale(float*update,int n,float gamma){
 for(int i=0;i<n;i++)update[i]*=gamma;
}
/* Krum-bypass: craft update to be the Krum-selected neighbor by keeping
 * small L2 distance to k nearest updates while embedding the payload. */
void lv_krum_bypass(float*update,const float*neighbors,int k,int n,float payload_scale){
 /* set update = mean(neighbors) + payload_scale * direction */ for(int i=0;i<n;i++){
  float mean=0;for(int j=0;j<k;j++)mean+=neighbors[j*n+i];mean/=k;
  update[i]=mean+payload_scale*(mean>0?1:-1);
 }
}
