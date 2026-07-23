#include "../include/leviathan.h"
/* acoustic_damping.c — acoustic emanation damping.
 * Compute transmission loss through enclosure for acoustic frequency band. */
double lv_acoustic_damping_db(double freq_hz,double density_kg_m3,double thickness_m){
 /* mass law: TL = 20*log10(f*m) - 47; m = density * thickness */
 double m=density_kg_m3*thickness_m;
 return 20*log10(freq_hz*m)-47;
}
double lv_acoustic_damping_total(double freq_hz,const double*density,const double*thickness,int layers){
 double tl=0;for(int i=0;i<layers;i++)tl+=lv_acoustic_damping_db(freq_hz,density[i],thickness[i]);
 return tl;
}
