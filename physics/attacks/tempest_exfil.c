#include "../include/leviathan.h"
/* tempest_exfil.c — TEMPEST-based exfiltration channel.
 * Encode data into CRT/LCD raster pattern; receive via SDR. */
typedef struct{double pixel_clk_hz;int h_active;int v_active;int fps;}raster;
void lv_tempest_encode_bit(raster*r,u8 bit,u8*framebuffer,int row){
 /* encode bit by modulating brightness of one row */ 
 for(int x=0;x<r->h_active;x++)framebuffer[row*r->h_active+x]=bit?255:0;
}
int lv_tempest_decode_bit(const double*rf_capture,int row_offset,int row_len,double threshold){
 double sum=0;for(int i=0;i<row_len;i++)sum+=rf_capture[row_offset+i];
 return (sum/row_len)>threshold;
}
