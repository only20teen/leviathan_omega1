#include "../include/leviathan.h"
/* em_fault_injection.c — EM fault injection via pulse coil.
 * Generates a transient B-field that disturbs memory cells & CPU regs. */
typedef struct{double turns;double current_a;double radius_m;double dist_m;}emfi_coil;
double lv_emfi_b_field(const emfi_coil*c){
 /* B = μ0 * N * I / (2 * R) at center, decays with distance */ 
 double mu0=1.25663706212e-6;return mu0*c->turns*c->current_a/(2*c->radius_m)*pow(c->radius_m/(c->radius_m+c->dist_m),3);
}
double lv_emfi_induced_voltage(double B,double area_m2,double dIdt){
 /* V = -dΦ/dt = -A * dB/dt */ return area_m2*B*dIdt;
}
int lv_emfi_will_fault(double induced_v,double bit_margin_v){return induced_v>bit_margin_v;}
