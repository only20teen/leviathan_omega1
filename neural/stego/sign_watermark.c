#include "../include/leviathan.h"
/* sign_watermark.c — sign-of-weights zero-bit watermark (RIGA).
 * Force sign of selected weights; verifier checks sign distribution. */
typedef struct{int*indices;int n;}sign_key;
void lv_sign_wm_embed(float*weights,const sign_key*key){
 for(int i=0;i<key->n;i++){int idx=key->indices[i];u32*bits=(u32*)&weights[idx];
  *bits=(*bits)|0x40000000u; /* force sign bit = 0 (positive) */}
}
int lv_sign_wm_verify(const float*weights,const sign_key*key){
 int count=0;for(int i=0;i<key->n;i++){int idx=key->indices[i];
  u32 bits=*(const u32*)&weights[idx];if(!(bits&0x80000000u))count++;}
 return count>key->n*0.85f;
}
