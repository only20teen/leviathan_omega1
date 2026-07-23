#include "../include/leviathan.h"
/* shannon_hartley.c — Shannon-Hartley theorem & MIMO capacity. */
double lv_shannon_hartley(double bw_hz,double snr_linear){return bw_hz*log2(1+snr_linear);}
double lv_mimo_capacity(int n_tx,int n_rx,double snr_linear,double bw_hz){
 int min_n=n_tx<n_rx?n_tx:n_rx;return bw_hz*min_n*log2(1+snr_linear/n_tx);
}
double lv_bandlimited_capacity(double sample_rate,double noise_variance,double signal_variance){
 return 0.5*log2(1+signal_variance/noise_variance);
}
