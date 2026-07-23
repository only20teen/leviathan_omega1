#include "../include/leviathan.h"
/* trigger_backdoor.c — backdoor-as-watermark.
 * A backdoor trigger with specific class output acts as a model
 * fingerprint: the model owner queries with trigger and verifies output. */
typedef struct{int H,Wd;int*mask;float*vals;int target;}trigger_wm;
void lv_trigger_wm_apply(float*img,const trigger_wm*t){
 for(int i=0;i<t->H*t->Wd;i++)if(t->mask[i])for(int c=0;c<3;c++)img[i*3+c]=t->vals[i*3+c];
}
int lv_trigger_wm_verify(int predicted,const trigger_wm*t){return predicted==t->target;}
