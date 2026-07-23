#include "../include/leviathan.h"
/* threshold.c — norm-bounding threshold defense bypass.
 * Splits a large poison update into many small ones that each pass
 * the L2 norm filter individually. */
void lv_threshold_split(const float*poison,float*chunks,int n,int n_chunks){
 /* divide poison into n_chunks parts, each scaled to pass L2 threshold */
 float norm=0;for(int i=0;i<n;i++)norm+=poison[i]*poison[i];norm=sqrtf(norm);
 for(int c=0;c<n_chunks;c++)for(int i=0;i<n;i++){
  chunks[c*n+i]=poison[i]/(float)n_chunks;
 }
}
