#include "../include/leviathan.h"
/* gyro_model.c — MEMS gyroscope physical model with rate noise & drift. */
typedef struct{double bias_dps;double arw_dph_thz;double bandwidth_hz;}gyro_cfg;
double lv_gyro_sample(const gyro_cfg*g,double true_dps){
 double noise=g->arw_dph_thz*sqrt(g->bandwidth_hz)/3600.0;
 return true_dps+g->bias_dps+noise*(((double)rand()/RAND_MAX)*2-1);
}
double lv_gyro_integrate_drift(const gyro_cfg*g,double t_s){
 /* ARW drift accumulates as sqrt(t) */ return g->arw_dph_thz*sqrt(t_s)*60;
}
