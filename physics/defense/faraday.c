#include "../include/leviathan.h"
/* faraday.c — Faraday cage shielding effectiveness model. */
typedef struct{double material_conductivity;double thickness_m;double permeability_r;double frequency_hz;}faraday;
double lv_faraday_attenuation_db(const faraday*f){
 /* absorption loss A = 3.34 * t * sqrt(σ * μ * f) */ 
 double t=f->thickness_m;double sigma=f->material_conductivity;double mu=f->permeability_r;double freq=f->frequency_hz;
 double A=3.34*t*sqrt(sigma*mu*freq);
 /* reflection loss R = 168 - 10*log10(σ * f * r^2) (plane wave) */ 
 double R=168-10*log10(sigma*freq*mu)+20*log10(120*M_PI);
 return A+R;
}
int lv_faraday_effective(const faraday*f,double required_db){
 return lv_faraday_attenuation_db(f)>required_db;
}
