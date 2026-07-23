#include "../include/leviathan.h"
/* kinetics.c — Arrhenius reaction kinetics.
 * k = A * exp(-Ea / (R*T)); half-life; equilibrium constant. */
extern const double LV_R;
double lv_arrhenius_k(double A,double Ea,double T_K){return A*exp(-Ea/(LV_R*T_K));}
double lv_half_life(double k){return 0.693/k;}
double lv_eq_constant(double dG_J_mol,double T_K){return exp(-dG_J_mol/(LV_R*T_K));}
double lv_yield_actual(double theoretical,double actual){return actual/theoretical*100.0;}
double lv_le_chatelier_shift(double Q,double K){return Q<K?1.0:(Q>K?-1.0:0);}
