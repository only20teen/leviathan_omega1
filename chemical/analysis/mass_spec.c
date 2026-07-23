#include "../include/leviathan.h"
/* mass_spec.c — mass spectrometry pattern matching.
 * Given m/z peaks, find best-matching compound from a library. */
typedef struct{const char*name;double mz[8];int n_peaks;}ms_compound;
static const ms_compound lv_ms_lib[]={
 {"caffeine",{194,109,67,55,42,0,0,0},5},
 {"ethanol",{46,45,31,29,0,0,0,0},4},
 {"water",{18,17,16,0,0,0,0,0},3},
 {0,{0},0}
};
const ms_compound* lv_ms_identify(const double*peaks,int n){
 int best_score=0;const ms_compound*best=0;
 for(int i=0;lv_ms_lib[i].name;i++){int score=0;
  for(int j=0;j<lv_ms_lib[i].n_peaks;j++)for(int k=0;k<n;k++)if(fabs(peaks[k]-lv_ms_lib[i].mz[j])<0.5){score++;break;}
  if(score>best_score){best_score=score;best=&lv_ms_lib[i];}
 }
 return best;
}
