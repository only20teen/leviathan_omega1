#include "../include/leviathan.h"
/* laser_microphone.c — laser microphone attack.
 * Laser reflected off window; photodetector recovers audio. */
typedef struct{double laser_power_mw;double wavelength_nm;double distance_m;double detector_aperture_mm2;}laser_mic;
double lv_laser_mic_snr(const laser_mic*l,double ambient_lux){
 double photon_energy=1240.0/l->wavelength_nm; /* eV*nm → eV */
 double reflected=l->laser_power_mw*l->distance_m*0.1; /* toy reflectance */
 double noise=ambient_lux*0.001;
 return 10*log10(reflected/(noise+1e-9));
}
double lv_laser_mic_doppler(double freq_hz,double window_velocity_m_s){
 /* Δf = 2 v f / c */ return 2*window_velocity_m_s*freq_hz/299792458.0;
}
