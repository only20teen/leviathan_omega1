#include "../include/leviathan.h"
/* hamming_dpa.c — Differential Power Analysis via Hamming-weight
 * leakage model. Recovers AES key byte k* by maximizing correlation
 * between predicted power (HW(SBOX(p⊕k))) and observed power traces.
 * Reference: Kocher-Jaffe-Jun 1999. */
static u8 dm_aes_sbox[256]; /* filled by test */
static int dm_hamming_weight(u8 x){int c=0;while(x){c+=x&1;x>>=1;}return c;}
static double dm_corr(int*x,int*y,int n){
 double sx=0,sy=0,sxx=0,syy=0,sxy=0;
 for(int i=0;i<n;i++){sx+=x[i];sy+=y[i];sxx+=x[i]*x[i];syy+=y[i]*y[i];sxy+=x[i]*y[i];}
 double num=n*sxy-sx*sy;double den=sqrt((n*sxx-sx*sx)*(n*syy-sy*sy));
 return den?num/den:0;
}
u8 dm_dpa_recover_byte(u8*pt,u8*power,int n){
 int best_k=0;double best_c=0;
 for(int k=0;k<256;k++){
  int hw[1024];for(int i=0;i<n;i++)hw[i]=dm_hamming_weight(dm_aes_sbox[pt[i]^k]);
  double c=dm_corr(hw,(int*)power,n);
  if(c>best_c){best_c=c;best_k=k;}
 }
 return (u8)best_k;
}
void dm_hamming_dpa_test(void){
 for(int i=0;i<256;i++)dm_aes_sbox[i]=(u8)(i*7+3); /* toy SBOX */
 u8 pt[8]={0,1,2,3,4,5,6,7};int pw[8];u8 k=42;
 for(int i=0;i<8;i++)pw[i]=dm_hamming_weight(dm_aes_sbox[pt[i]^k]);
 if(dm_dpa_recover_byte(pt,pw,8)!=k)ExitProcess(1);
}
