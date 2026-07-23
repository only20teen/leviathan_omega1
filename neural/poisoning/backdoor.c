#include "../include/leviathan.h"
/* backdoor.c — BadNets trigger injection (Gu 2017).
 * Embeds a small trigger pattern; when present, model outputs target. */
typedef struct{int H,Wd;int*trigger_mask;float*trigger_vals;}backdoor_pattern;
void lv_backdoor_apply(float*img,const backdoor_pattern*bp){
 for(int i=0;i<bp->H*bp->Wd;i++){if(bp->trigger_mask[i]){for(int c=0;c<3;c++)img[i*3+c]=bp->trigger_vals[i*3+c];}}
}
/* poisoning: inject trigger into a fraction of training samples + relabel */
void lv_backdoor_poison(float*imgs,int*labels,int n,int img_sz,const backdoor_pattern*bp,float poison_frac,int target){
 int count=(int)(n*poison_frac);
 for(int i=0;i<count;i++){int idx=rand()%n;lv_backdoor_apply(imgs+idx*img_sz,bp);labels[idx]=target;}
}
