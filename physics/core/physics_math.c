#include "../include/leviathan.h"
/* physics_math.c — physics-flavored math: blackbody, Wien, Stefan-Boltzmann,
 * Johnson-Nyquist noise, shot noise, RC/LC transients. */
extern const double LV_K, LV_H, LV_E;
double lv_planck_spectrum(double freq,double T){
 /* spectral radiance per Hz: B = (2hf^3/c^2) / (exp(hf/kT) - 1) */
 double x=(LV_H*freq)/(LV_K*T);if(x>700)return 0;
 return (2*LV_H*freq*freq*freq/(LV_C*LV_C))/(exp(x)-1);
}
double lv_stefan_boltzmann(double T){ /* total power radiated per m^2 */
 const double sigma=5.670374419e-8;return sigma*T*T*T*T;
}
double lv_wien_displacement(double T){ /* peak wavelength in meters */
 return 2.897771955e-3/T;
}
double lv_johnson_noise(double R,double T,double BW){
 /* V_rms = sqrt(4 k T R BW) */ return sqrt(4*LV_K*T*R*BW);
}
double lv_shot_noise(double I,double BW){
 /* I_rms = sqrt(2 e I BW) */ return sqrt(2*LV_E*I*BW);
}
double lv_rc_decay(double V0,double R,double C,double t){
 return V0*exp(-t/(R*C));
}
double lv_lc_freq(double L,double C){return 1.0/(2*M_PI*sqrt(L*C));}
