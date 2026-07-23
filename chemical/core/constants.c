#include "../include/leviathan.h"
/* constants.c — chemical constants & molar masses. */
const double LV_NA=6.02214076e23; /* Avogadro */
const double LV_R=8.314462618;    /* gas constant J/(mol K) */
const double LV_FARADAY=96485.33212; /* C/mol */
const double LV_ATM=101325.0;     /* Pa */
const double LV_MW_H2O=18.015;const double LV_MW_CO2=44.01;const double LV_MW_O2=31.998;const double LV_MW_N2=28.014;
double lv_ideal_gas_moles(double P_pa,double V_m3,double T_K){return P_pa*V_m3/(LV_R*T_K);}
double lv_molar_mass(const char*formula){(void)formula;return 0;} /* parse SMILES in real impl */
double lv_stoich_ratio(double mol_a,double mol_b,double coeff_a,double coeff_b){return (mol_a/coeff_a)/(mol_b/coeff_b);}
