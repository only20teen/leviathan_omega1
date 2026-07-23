#include "../include/leviathan.h"
/* transmission.c — pathogen transmission & virulence models. */
typedef struct{double beta;double gamma;double mu;double N;}sir_params;
void lv_sir_step(const sir_params*p,double*S,double*I,double*R,double dt){
 double dS=-p->beta*(*S)*(*I)/p->N*dt;
 double dI=(p->beta*(*S)*(*I)/p->N-p->gamma*(*I)-p->mu*(*I))*dt;
 double dR=p->gamma*(*I)*dt;
 *S+=dS;*I+=dI;*R+=dR;if(*S<0)*S=0;if(*I<0)*I=0;
}
double lv_r0(const sir_params*p){return p->beta/(p->gamma+p->mu);}
double lv_herd_immunity_threshold(double r0){return 1-1/r0;}
