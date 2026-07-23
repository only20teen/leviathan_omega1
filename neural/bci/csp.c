#include "../include/leviathan.h"
/* csp.c — Common Spatial Patterns for motor-imagery classification.
 * Given two classes of EEG, computes spatial filters that maximize
 * variance ratio between classes. Log-variance features feed LDA. */
void lv_eig_2x2(float a,float b,float c,float*e1,float*e2){
 float tr=a+c,det=a*c-b*b,disc=sqrtf(tr*tr/4-det);
 *e1=tr/2+disc;*e2=tr/2-disc;
}
void lv_csp_compute(const float*covA,const float*covB,int ch,float*W){
 /* generalized eigenvalue of covA * inv(covB) — closed form for 2x2 case */
 /* For ch>2 fall back to power-iteration; here we present 2-channel. */
 float detB=covB[0]*covB[3]-covB[1]*covB[2];
 float invB[4]={covB[3]/detB,-covB[1]/detB,-covB[2]/detB,covB[0]/detB};
 float M[4]={covA[0]*invB[0]+covA[1]*invB[2],covA[0]*invB[1]+covA[1]*invB[3],
            covA[2]*invB[0]+covA[3]*invB[2],covA[2]*invB[1]+covA[3]*invB[3]};
 float e1,e2;lv_eig_2x2(M[0],M[1],M[3],&e1,&e2);
 /* eigenvector for e1 */
 float v[2];if(fabsf(M[1])>1e-6f){v[0]=e1-M[3];v[1]=M[1];}else{v[0]=1;v[1]=0;}
 float norm=sqrtf(v[0]*v[0]+v[1]*v[1]);v[0]/=norm;v[1]/=norm;
 W[0]=v[0];W[1]=v[1];W[2]=-v[1];W[3]=v[0];
}
float lv_csp_feature(const float*eeg,const float*W,int ch,int n){
 /* log-variance of W*eeg */ float var=0,mean=0;
 for(int i=0;i<n;i++){float proj=W[0]*eeg[i*ch]+W[1]*eeg[i*ch+1];mean+=proj;var+=proj*proj;}
 mean/=n;var=var/n-mean*mean;return logf(var+1e-9f);
}
