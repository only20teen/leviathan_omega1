#include "../include/leviathan.h"
/* tbt_backdoor.c — Triggerless, Bijective, Targeted backdoor (TBT).
 * Uses a transformation (e.g. specific style) as trigger — no visible patch. */
typedef struct{float style_vec[64];}tbt_style;
void lv_tbt_apply(float*img,const tbt_style*s,int n){
 /* apply style by adding style vector to low-frequency components */ for(int i=0;i<64&&i<n;i++)img[i]+=s->style_vec[i]*0.02f;
}
int lv_tbt_detect_trigger(const float*img,const tbt_style*s,int n){
 /* match inner product against style_vec */ float dot=0;for(int i=0;i<64&&i<n;i++)dot+=img[i]*s->style_vec[i];
 return dot>0.5f;
}
