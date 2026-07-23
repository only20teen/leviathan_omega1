#include "../include/leviathan.h"
/* motor_imagery.c — left/right hand imagery classifier using CSP+LDA. */
typedef struct{float W[4];float w[3];}mi_model;
void lv_mi_train(mi_model*m,const float*covA,const float*covB,const float*feats,int n,const int*labels){
 /* CSP spatial filter */ extern void lv_csp_compute(const float*,const float*,int,float*);
 lv_csp_compute(covA,covB,2,m->W);
 /* LDA w^T x + b — closed-form: w = inv(Sw) * (mu1 - mu0) */
 float mu0[2]={0},mu1[2]={0};int n0=0,n1=0;
 for(int i=0;i<n;i++){if(labels[i]==0){mu0[0]+=feats[i*2];mu0[1]+=feats[i*2+1];n0++;}else{mu1[0]+=feats[i*2];mu1[1]+=feats[i*2+1];n1++;}}
 mu0[0]/=n0;mu0[1]/=n0;mu1[0]/=n1;mu1[1]/=n1;
 /* within-class scatter, closed-form 2x2 */
 float Sw[4]={0};
 for(int i=0;i<n;i++){float*mu=labels[i]?mu1:mu0;float d0=feats[i*2]-mu[0],d1=feats[i*2+1]-mu[1];Sw[0]+=d0*d0;Sw[1]+=d0*d1;Sw[2]+=d0*d1;Sw[3]+=d1*d1;}
 float det=Sw[0]*Sw[3]-Sw[1]*Sw[2];float inv[4]={Sw[3]/det,-Sw[1]/det,-Sw[2]/det,Sw[0]/det};
 float diff[2]={mu1[0]-mu0[0],mu1[1]-mu0[1]};
 m->w[0]=inv[0]*diff[0]+inv[1]*diff[1];m->w[1]=inv[2]*diff[0]+inv[3]*diff[1];
 m->w[2]=-(m->w[0]*(mu0[0]+mu1[0])/2+m->w[1]*(mu0[1]+mu1[1])/2);
}
int lv_mi_classify(const mi_model*m,const float*feat2){return (m->w[0]*feat2[0]+m->w[1]*feat2[1]+m->w[2])>0?1:0;}
