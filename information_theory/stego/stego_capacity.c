#include "../include/leviathan.h"
/* stego_capacity.c — steganographic channel capacity.
 * Based on Cachin's definition: capacity = KL(cover,stego) threshold. */
double lv_stego_capacity(const double*p_cover,const double*p_stego,int n){
 extern double lv_kl_divergence(const double*,const double*,int);
 double D=lv_kl_divergence(p_stego,p_cover,n);
 return D<1e-12?1e9:1.0/D; /* higher KL → lower capacity */
}
double lv_stego_detectability(const double*p_cover,const double*p_stego,int n){
 extern double lv_kl_divergence(const double*,const double*,int);
 return lv_kl_divergence(p_stego,p_cover,n);
}
int lv_stego_secure(const double*p_cover,const double*p_stego,int n,double threshold){
 return lv_stego_detectability(p_cover,p_stego,n)<threshold;
}
