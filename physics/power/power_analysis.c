#include "../include/leviathan.h"
/* power_analysis.c — power side-channel: simple/differential/correlation.
 * Models power draw as Hamming weight of state transitions. */
typedef struct{double vcc;double r_pullup;double load_pf;}power_setup;
double lv_power_trace_hamming(u8*state_a,u8*state_b,int n,const power_setup*p){
 /* ΔV = I * R; I ~ C * dV/dt; energy per bit flip ~ C V^2 */ double flips=0;
 for(int i=0;i<n;i++){u8 diff=state_a[i]^state_b[i];while(diff){flips+=diff&1;diff>>=1;}}
 return flips*p->load_pf*p->vcc*p->vcc;
}
void lv_power_spa(u8*state,int n,double*trace,const power_setup*p){
 /* Simple Power Analysis: instantaneous power per state */ for(int s=0;s<n;s++){
  u8 x=state[s];int hw=0;while(x){hw+=x&1;x>>=1;}trace[s]=hw*p->load_pf*p->vcc*p->vcc;}
}
double lv_power_dpa_correlation(const double*traces_a,const double*traces_b,int n){
 double ma=0,mb=0;for(int i=0;i<n;i++){ma+=traces_a[i];mb+=traces_b[i];}ma/=n;mb/=n;
 double cov=0,va=0,vb=0;for(int i=0;i<n;i++){double da=traces_a[i]-ma,db=traces_b[i]-mb;cov+=da*db;va+=da*da;vb+=db*db;}
 return cov/sqrt(va*vb);
}
