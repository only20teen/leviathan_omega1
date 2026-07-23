#include "../include/leviathan.h"
/* thermal_shield.c — thermal signature shielding.
 * Reduces IR detectability by masking hot surfaces with cooling or
 * reflective covers. */
typedef struct{double original_T;double ambient_T;double reflectivity;double area_m2;}thermal_target;
double lv_thermal_shield_apparent_temp(const thermal_target*t,double shield_emissivity){
 /* apparent temperature after shielding: mix object & ambient radiance */ double T_obj=t->original_T,T_amb=t->ambient_T;
 return pow(shield_emissivity*pow(T_obj,4)+(1-shield_emissivity)*pow(T_amb,4),0.25);
}
double lv_thermal_shield_detect_range(const thermal_target*t,double shield_emissivity,double sensor_nei_w){
 extern double lv_thermal_total_power(const void*);/* toy */
 double sigma=5.670374419e-8;
 double apparent=lv_thermal_shield_apparent_temp(t,shield_emissivity);
 double p=shield_emissivity*sigma*pow(apparent,4)*t->area_m2;
 return sqrt(p/sensor_nei_w);
}
