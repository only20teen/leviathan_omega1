#include "../include/leviathan.h"
/* cozy_patch.c — preemptive cozy patches.
 * Pre-emptively embed our own benign triggers so adversarial patches
 * attempting to backdoor the model collide with our watermark. */
typedef struct{int H,Wd;int*mask;float*vals;}cozy_trigger;
void lv_cozy_patch_apply(float*img,const cozy_trigger*t){
 for(int i=0;i<t->H*t->Wd;i++)if(t->mask[i])for(int c=0;c<3;c++)img[i*3+c]=t->vals[i*3+c];
}
