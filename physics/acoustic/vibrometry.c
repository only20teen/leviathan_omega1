#include "../include/leviathan.h"
/* vibrometry.c — laser Doppler vibrometry for remote audio recovery.
 * Reflect laser off window/glass; demodulate Doppler shift to recover
 * interior speech. Models SNR vs distance, glass thickness. */
double lv_vibrometry_doppler(double freq_hz,double velocity_m_s){
 /* Δf = 2 v f / c */ return 2*velocity_m_s*freq_hz/299792458.0;
}
double lv_vibrometry_snr(double laser_power_mw,double dist_m,double glass_refl){
 /* SNR ~ P * refl / d^2 */ double p=laser_power_mw*glass_refl/(dist_m*dist_m);
 return 10*log10(p*1000); /* dB */
}
