#include "../include/leviathan.h"
/* mag_model.c — magnetometer physical model.
 * Earth field: 25-65 μT. Disturbances from ferrous objects or coils. */
typedef struct{double bias_ut;double noise_ut;double inclination_deg;}mag_cfg;
double lv_mag_sample(const mag_cfg*m,double field_ut){
 double noise=m->noise_ut*(((double)rand()/RAND_MAX)*2-1);
 return field_ut+m->bias_ut+noise;
}
double lv_mag_detect_ferrous(const double*mag_x,const double*mag_y,const double*mag_z,int n,double baseline_ut){
 /* deviation from baseline indicates ferrous object nearby */ double dev=0;
 for(int i=0;i<n;i++){double m=sqrt(mag_x[i]*mag_x[i]+mag_y[i]*mag_y[i]+mag_z[i]*mag_z[i]);double d=m-baseline_ut;if(fabs(d)>dev)dev=fabs(d);}
 return dev>baseline_ut*0.05; /* 5% deviation = ferrous detected */
}
