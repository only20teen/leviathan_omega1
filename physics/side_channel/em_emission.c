#include "../include/leviathan.h"
/* em_emission.c — EM emanation model for TEMPEST side-channels.
 * Computes expected emanation frequency & power from a digital signal
 * based on clock frequency, edge rate, and antenna geometry. */
extern double lv_w2dbm(double);
typedef struct{double clock_hz;double edge_ns;double loop_area_mm2;double dist_m;}em_src;
double lv_em_harmonic_power(const em_src*s,int n_harmonic){
 /* dI/dt * loop area → radiated power ~ (2πf/c)^2 * A * I^2 */
 double f=s->clock_hz*n_harmonic;double lambda=299792458.0/f;
 double A=s->loop_area_mm2*1e-6; /* m^2 */
 /* very rough near-to-far field transition at λ/(2π) */ 
 double p=1e-15*A*f*f/(299792458.0); /* toy scaling */
 return lv_w2dbm(p);
}
double lv_em_path_loss(double freq_hz,double dist_m){
 double lambda=299792458.0/freq_hz;return 20*log10(4*M_PI*dist_m/lambda);
}
