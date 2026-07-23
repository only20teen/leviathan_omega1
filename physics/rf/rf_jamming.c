#include "../include/leviathan.h"
/* rf_jamming.c — RF jamming model: barrage, swept, follower jammer.
 * Computes J/S ratio and effective comm disruption range. */
double lv_rf_jammer_js(double jammer_p_w,double target_p_w,double jam_dist_m,double tgt_dist_m){
 /* J/S = (Pj/Pt) * (Dt/Dj)^2 */ double js=jammer_p_w/target_p_w*pow(tgt_dist_m/jam_dist_m,2);
 return 10*log10(js);
}
int lv_rf_jammer_effective(double js_db,double threshold_db){return js_db>threshold_db;}
double lv_rf_barrage_bw(double total_p_w,double per_hz_p,double noise_floor_w){
 /* max bandwidth the jammer can raise above noise floor */ return total_p_w/per_hz_p;
}
