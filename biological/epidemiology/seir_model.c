#include "../include/leviathan.h"
/* seir_model.c — SEIR (Susceptible-Exposed-Infectious-Recovered). */
typedef struct{double beta,sigma,gamma,mu,N;}seir_params;
void lv_seir_step(const seir_params*p,double*S,double*E,double*I,double*R,double dt){
 double dS=-p->beta*(*S)*(*I)/p->N*dt;
 double dE=(p->beta*(*S)*(*I)/p->N-p->sigma*(*E))*dt;
 double dI=(p->sigma*(*E)-p->gamma*(*I)-p->mu*(*I))*dt;
 double dR=p->gamma*(*I)*dt;
 *S+=dS;*E+=dE;*I+=dI;*R+=dR;if(*S<0)*S=0;if(*E<0)*E=0;if(*I<0)*I=0;
}
double lv_seir_r0(const seir_params*p){return p->beta*p->sigma/((p->gamma+p->mu)*p->sigma);}
