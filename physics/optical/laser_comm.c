#include "../include/leviathan.h"
/* laser_comm.c — free-space optical comms (laser link) for covert exfil
 * when RF is being monitored. Models link budget & achievable data rate. */
typedef struct{double tx_power_dbm;double tx_gain_db;double distance_m;double rx_aperture_m2;double rx_nf_db;}laser_link;
double lv_laser_link_budget(const laser_link*l){
 double lambda=1550e-9;double spread_loss=20*log10(4*M_PI*l->distance_m/lambda);
 double rx_gain=10*log10(4*M_PI*l->rx_aperture_m2/(lambda*lambda));
 return l->tx_power_dbm+l->tx_gain_db-spread_loss+rx_gain-l->rx_nf_db;
}
double lv_laser_max_rate(double link_margin_db){
 /* Shannon: rate = BW * log2(1 + 10^(margin/10)) */
 double noise_floor_dbm=-100.0;double snr=link_margin_db;
 return 1e6*log2(1+pow(10,snr/10)); /* MHz-scale */
}
