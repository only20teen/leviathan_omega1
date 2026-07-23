#include "../include/leviathan.h"
/* awgn_channel.c — Additive White Gaussian Noise channel capacity.
 * C = B * log2(1 + SNR); Shannon-Hartley theorem. */
double lv_awgn_capacity(double bw_hz,double snr_linear){return bw_hz*log2(1+snr_linear);}
double lv_awgn_capacity_db(double bw_hz,double snr_db){return bw_hz*log2(1+pow(10,snr_db/10));}
double lv_bsc_capacity(double p){ /* binary symmetric channel */
 if(p==0||p==1)return 1;return 1-(-p*log2(p)-(1-p)*log2(1-p));}
double lv_bec_capacity(double epsilon){return 1-epsilon;} /* binary erasure channel */
