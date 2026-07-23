#include "../include/leviathan.h"
/* equilibrium.c — equilibrium & Le Chatelier modeling. */
double lv_equilibrium_pressure(double Kp,double n_products,double n_reactants,double T_K){
 extern const double LV_R;
 /* simplified: P = (Kp * n_reactants / n_products) ^ (1/delta_n) */ double dn=n_products-n_reactants;
 if(dn==0)return Kp;return pow(Kp,dn>0?1.0/dn:-1.0/dn);
}
double lv_buffer_ph(double pKa,double conc_acid,double conc_base){return pKa+log10(conc_base/conc_acid);}
double lv_henderson_hasselbalch(double pKa,double ratio){return pKa+log10(ratio);}
