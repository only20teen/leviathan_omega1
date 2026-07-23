#include "../include/leviathan.h"
/* baro_model.c — barometric pressure sensor.
 * Used for indoor-floor-detection (height via pressure gradient). */
typedef struct{double bias_pa;double noise_pa;double sea_level_pa;}baro_cfg;
double lv_baro_sample(const baro_cfg*b,double altitude_m){
 /* P = P0 * exp(-Mgh/RT) ≈ P0 - 12 Pa/m */ double p=b->sea_level_pa-12*altitude_m;
 return p+b->bias_pa+b->noise_pa*(((double)rand()/RAND_MAX)*2-1);
}
double lv_baro_altitude_estimate(const baro_cfg*b,double pressure_pa){
 /* inverse: h = (P0 - P) / 12 */ return (b->sea_level_pa-pressure_pa)/12;
}
