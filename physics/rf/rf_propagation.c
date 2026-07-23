#include "../include/leviathan.h"
/* rf_propagation.c — RF path loss & shadowing models.
 * Free-space, two-ray, Okumura-Hata; returns received signal power. */
extern double lv_w2dbm(double);
double lv_rf_free_space(double tx_dbm,double freq_hz,double dist_m){
 double lambda=299792458.0/freq_hz;double fspl=20*log10(4*M_PI*dist_m/lambda);
 return tx_dbm-fspl;
}
double lv_rf_two_ray(double tx_dbm,double freq_hz,double h_tx,double h_rx,double dist_m){
 /* two-ray ground reflection: PL = 40log(d) - 20log(h_tx*h_rx) + 20log(f) - 27.55 */
 double pl=40*log10(dist_m)-20*log10(h_tx*h_rx)+20*log10(freq_hz)-147.55;
 return tx_dbm-pl;
}
double lv_rf_fresnel_zone(double freq_hz,double d1_m,double d2_m){
 /* first Fresnel zone radius at distance d1 from tx, d2 from rx */
 double lambda=299792458.0/freq_hz;
 return sqrt(lambda*d1_m*d2_m/(d1_m+d2_m));
}
