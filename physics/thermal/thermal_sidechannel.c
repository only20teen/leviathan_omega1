#include "../include/leviathan.h"
/* thermal_sidechannel.c — heat-based side channel.
 * A target's CPU temperature, measured via its thermal sensor leak or
 * via adjacent thermistor, leaks workload type & key material. */
double lv_thermal_power_dissipation(double cpu_load_pct,double tdp_w){
 return cpu_load_pct/100.0*tdp_w;
}
double lv_thermal_transient(double t,double thermal_resistance,double thermal_capacitance,double power){
 /* first-order thermal model: τ = R*C; ΔT = R*P*(1-e^{-t/RC}) */
 double tau=thermal_resistance*thermal_capacitance;
 return thermal_resistance*power*(1.0-exp(-t/tau));
}
