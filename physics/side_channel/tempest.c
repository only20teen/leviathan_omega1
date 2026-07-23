#include "../include/leviathan.h"
/* tempest.c — TEMPEST video signal reconstruction.
 * Models the emanation of a CRT/LCD raster, estimates the recoverable
 * pixel data from RF capture at distance d. */
typedef struct{double pixel_clk_hz;double h_lines;double v_freq_hz;double refresh_hz;}tempest_src;
double lv_tempest_bandwidth(const tempest_src*s){
 return s->pixel_clk_hz*s->h_lines*s->v_freq_hz; /* pixel rate * lines * frames */
}
double lv_tempest_resolution_recoverable(const tempest_src*s,double capture_bw,double dist_m){
 double needed=lv_tempest_bandwidth(s);
 /* fraction of recoverable pixels ~ BW_capture/BW_needed, attenuated by distance */
 double frac=capture_bw/needed*(1.0/(1.0+dist_m*dist_m*0.01));
 return frac;
}
