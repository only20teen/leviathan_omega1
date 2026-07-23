#include "../include/leviathan.h"
/* label_flip.c — label-flipping attack.
 * Flips a fraction of labels to a target class to corrupt training. */
void lv_label_flip(int*labels,int n,float flip_frac,int target_class){
 int count=(int)(n*flip_frac);
 for(int i=0;i<count;i++){int idx=rand()%n;labels[idx]=target_class;}
}
