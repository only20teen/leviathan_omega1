#include "../include/leviathan.h"
/* weight_share.c — weight tying / hashing.
 * Multiple layers share a single weight tensor via hash function. */
typedef struct{float*table;int table_size;int layer_seed;}weight_share;
float lv_weight_share_lookup(const weight_share*ws,int layer,int row,int col){
 u32 h=ws->layer_seed+layer*73856093u+row*19349663u+col*83492791u;
 return ws->table[h%ws->table_size];
}
void lv_weight_share_update(weight_share*ws,int layer,int row,int col,float v,float lr){
 u32 h=ws->layer_seed+layer*73856093u+row*19349663u+col*83492791u;
 ws->table[h%ws->table_size]-=lr*v;
}
