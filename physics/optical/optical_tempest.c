#include "../include/leviathan.h"
/* optical_tempest.c — optical TEMPEST: LED brightness modulation leaks
 * data. Status LEDs on routers/modems can be modulated by serial traffic.
 * Reference: Joe Loughry & David Umphress 2002. */
typedef struct{double led_candela;double distance_m;double sample_rate_hz;}opt_src;
double lv_optical_bandwidth(const opt_src*s){return s->sample_rate_hz/2;} /* Nyquist */
double lv_optical_photons_per_bit(const opt_src*s){
 /* photons arriving at detector: photons = I * A / (h * ν) * t_bit */
 extern const double LV_H;
 double wavelength=630e-9;double freq=299792458.0/wavelength;
 double intensity=s->led_candela/(s->distance_m*s->distance_m);
 double bit_time=1.0/s->sample_rate_hz;
 double detector_area=1e-6; /* m^2 */
 return intensity*detector_area*bit_time/(LV_H*freq);
}
