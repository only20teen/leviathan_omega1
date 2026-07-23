#include "../include/leviathan.h"
/* vaccine_efficacy.c — vaccine efficacy & antibody response model. */
typedef struct{double initial_efficacy;double decay_per_year;double variant_evasion;}vax_model;
double lv_vax_efficacy(const vax_model*v,double years_since){
 return v->initial_efficacy*pow(1-v->decay_per_year,years_since)*(1-v->variant_evasion);
}
double lv_antibody_titer(double initial,double half_life_days,double t_days){
 return initial*pow(0.5,t_days/half_life_days);
}
double lv_booster_needed(double current_titer,double threshold){return current_titer<threshold?1:0;}
