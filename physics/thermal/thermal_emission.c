#include "../include/leviathan.h"
/* thermal_emission.c — thermal/IR signature modeling.
 * Compute IR radiance of an object given temperature, emissivity. */
extern double lv_planck_spectrum(double,double);
extern double lv_stefan_boltzmann(double);
typedef struct{double T;double emissivity;double area_m2;}thermal_obj;
double lv_thermal_total_power(const thermal_obj*o){
 return o->emissivity*lv_stefan_boltzmann(o->T)*o->area_m2;
}
double lv_thermal_peak_wavelength(double T){extern double lv_wien_displacement(double);return lv_wien_displacement(T);}
double lv_thermal_detect_range(const thermal_obj*o,double sensor_nei_w){
 /* NEI = noise-equivalent irradiance; range ~ sqrt(Power / NEI) */ 
 double p=lv_thermal_total_power(o);
 return sqrt(p/sensor_nei_w);
}
