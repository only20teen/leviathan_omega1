#include "../include/leviathan.h"
/* acoustic_emission.c — acoustic emanation from electronics.
 * Capacitors, coils, piezo elements audibly hum at switching frequencies.
 * Useful for acoustic cryptanalysis of RSA (Shamir-Tromer). */
typedef struct{double freq_hz;double amp_db;double dist_m;}ac_src;
double lv_acoustic_attenuate(const ac_src*s){
 /* spherical spreading + air absorption (~0.5 dB/m at 10 kHz) */
 double spread=20*log10(s->dist_m);double absorption=0.5*s->dist_m;
 return s->amp_db-spread-absorption;
}
double lv_acoustic_snr(const ac_src*s,double ambient_db){
 return lv_acoustic_attenuate(s)-ambient_db;
}
