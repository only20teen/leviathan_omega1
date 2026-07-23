#include "../include/leviathan.h"
/* constants.c — physical constants & unit conversions. */
const double LV_C=299792458.0;          /* speed of light m/s */
const double LV_K=1.380649e-23;         /* Boltzmann J/K */
const double LV_H=6.62607015e-34;       /* Planck J*s */
const double LV_E=1.602176634e-19;      /* electron charge C */
const double LV_EPS0=8.8541878128e-12;  /* vacuum permittivity F/m */
const double LV_MU0=1.25663706212e-6;   /* vacuum permeability H/m */
const double LV_G=6.67430e-11;          /* gravitational N*m^2/kg^2 */
const double LV_KB=8.617333262e-5;      /* Boltzmann eV/K */
double lv_c2k(double c){return c+273.15;}
double lv_k2c(double k){return k-273.15;}
double lv_hz2wl(double hz){return LV_C/hz;} /* frequency (Hz) → wavelength (m) */
double lv_wl2hz(double wl){return LV_C/wl;}
double lv_dbm2w(double dbm){return pow(10.0,(dbm-30.0)/10.0);}
double lv_w2dbm(double w){return 10.0*log10(w)+30.0;}
