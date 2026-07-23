#include "../include/leviathan.h"
/* dispersal.c — atmospheric dispersal model (Gaussian plume).
 * Concentration at distance x, crosswind y, height z from a source. */
typedef struct{double Q_g_s;double u_m_s;double H_m;double stability;}plume;
double lv_plume_concentration(const plume*p,double x_m,double y_m,double z_m){
 /* σ_y, σ_z depend on stability class & distance (Pasquill-Gifford) */
 extern const double LV_R;(void)LV_R;
 double sy=0.08*x_m/sqrt(1+0.0001*x_m); /* simplified */
 double sz=0.06*x_m/sqrt(1+0.0015*x_m);
 if(sy<1e-9||sz<1e-9)return 0;
 double term1=exp(-y_m*y_m/(2*sy*sy));
 double term2=exp(-(z_m-p->H_m)*(z_m-p->H_m)/(2*sz*sz))+exp(-(z_m+p->H_m)*(z_m+p->H_m)/(2*sz*sz));
 return p->Q_g_s/(2*M_PI*p->u_m_s*sy*sz)*term1*term2;
}
