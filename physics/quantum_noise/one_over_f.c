#include "../include/leviathan.h"
/* one_over_f.c — 1/f (pink) noise generator.
 * Voss-McCartney algorithm: sum of N independent noise sources with
 * different update rates. Models natural 1/f processes found in
 * electronics, geophysics, and biological systems. */
static int lv_pink_values[16];static int lv_pink_key=0;static int lv_pink_max_key=0x40000;
void lv_pink_init(int max_key){srand(__rdtsc());lv_pink_max_key=max_key;for(int i=0;i<16;i++)lv_pink_values[i]=rand()%65536;}
int lv_pink_next(void){
 /* binary counter to determine which generator to update */ int k=lv_pink_key;
 lv_pink_key=(lv_pink_key+1)&(lv_pink_max_key-1);
 int n=0;while(k){if(k&1)n++;k>>=1;}if(n<16)lv_pink_values[n]=rand()%65536;
 int sum=0;for(int i=0;i<16;i++)sum+=lv_pink_values[i];
 return sum>>4;
}
