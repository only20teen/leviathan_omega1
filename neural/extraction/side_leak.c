#include "../include/leviathan.h"
/* side_leak.c — timing/cache side-channel model extraction.
 * Measures per-layer cache-miss timing to recover layer depth & width. */
typedef struct{u64 layer_ticks[16];int n_layers;}side_profile;
void lv_side_profile_layer(side_profile*p,u64 t){
 p->layer_ticks[p->n_layers++]=t;
}
int lv_side_infer_width(const side_profile*p,int layer){
 /* approximation: cycles per FLOP * width. calibrate per hardware. */
 const float CYCLES_PER_FLOP=0.5f;
 if(layer>=p->n_layers)return -1;
 return (int)((float)p->layer_ticks[layer]*CYCLES_PER_FLOP);
}
int lv_side_infer_depth(const side_profile*p){return p->n_layers;}
