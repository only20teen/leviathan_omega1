#include "../include/leviathan.h"
/* cache_warm.c — KWC warmup scheduler.
 * Pre-touches weight pages so cold-cache misses don't spike first
 * inference latency. Warms L1/L2/L3 in tiled order. */
void lv_cache_warm(const void*weights,size_t sz){
 const u8*p=(const u8*)weights;
 /* touch every 64 bytes (one cache line) */ for(size_t i=0;i<sz;i+=64){volatile u8 v=p[i];(void)v;}
}
void lv_cache_warm_tiled(const void*weights,int rows,int cols,size_t elem_sz,int tile){
 const u8*base=(const u8*)weights;
 for(int r=0;r<rows;r+=tile){int rmax=(r+tile>rows)?rows:r+tile;
  for(int rr=r;rr<rmax;rr++)for(size_t i=0;i<cols*elem_sz;i+=64){volatile u8 v=base[rr*cols*elem_sz+i];(void)v;}}
}
