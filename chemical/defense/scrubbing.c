#include "../include/leviathan.h"
/* scrubbing.c — chemical scrubbing/neutralization model. */
typedef struct{double agent_mol;double scrubber_mol;double k_eff;double flow_L_s;}scrub;
double lv_scrub_efficiency(const scrub*s,double t_s){
 /* first-order: remaining = exp(-k * t * flow/agent_mol) */ 
 double rate=s->k_eff*t_s*s->flow_L_s/s->agent_mol;
 return 1.0-exp(-rate);
}
double lv_neutralize_ph(double acid_mol,double base_mol,double acid_pKa){
 double frac_base=base_mol/(acid_mol+base_mol+1e-9);
 return acid_pKa+log10(frac_base/(1-frac_base));
}
