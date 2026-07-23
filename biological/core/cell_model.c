#include "../include/leviathan.h"
/* cell_model.c — basic cell biochemistry constants & ATP yield. */
const double LV_ATP_MW=507.18;
const int LV_ATP_PER_GLUCOSE=36;
double lv_atp_yield(double glucose_mol){return glucose_mol*LV_ATP_PER_GLUCOSE;}
double lv_membrane_potential(double K_in,double K_out,double Na_in,double Na_out,double P_K,double P_Na){
 /* Goldman-Hodgkin-Katz equation */ extern const double LV_R;double T=310.0;
 double F=96485.0;double RTF=LV_R*T/F;
 return RTF*log((P_K*K_out+P_Na*Na_out)/(P_K*K_in+P_Na*Na_in));
}
