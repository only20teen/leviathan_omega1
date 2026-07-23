#include "../include/leviathan.h"
/* diff_cryptanalysis.c — Differential Distribution Table (DDT) builder.
 * For an SBOX, returns DDT[Δin][Δout] = count of x with S(x)⊕S(x⊕Δin)=Δout.
 * High DDT entries = best differential trails for key recovery. */
static int ddt[16][16];
int dm_diff_crypt_ddt(const int*sbox,int n,int di,int do_){
 int c=0;for(int x=0;x<n;x++)if((sbox[x]^sbox[x^di])==do_)c++;
 return c;
}
int dm_diff_crypt_max_bias(const int*sbox,int n){
 int mx=0;
 for(int di=1;di<n;di++)for(int do_=0;do_<n;do_++){int c=dm_diff_crypt_ddt(sbox,n,di,do_);if(c>mx)mx=c;}
 return mx;
}
void dm_diff_crypt_test(void){
 int sbox[16]={0xE,4,0xD,1,2,0xF,0xB,8,3,0xA,6,0xC,5,9,0,7};
 if(dm_diff_crypt_max_bias(sbox,16)<=0)ExitProcess(1);
}
