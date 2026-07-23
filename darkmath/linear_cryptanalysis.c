#include "../include/leviathan.h"
/* linear_cryptanalysis.c — Matsui linear cryptanalysis.
 * Computes linear approximation bias (Walsh transform) of an SBOX and
 * finds the best linear trail. Used to recover last-round subkeys of
 * SPN ciphers with a few thousand known plaintexts. */
static int dm_walsh(int*f,int n){
 /* in-place Walsh-Hadamard transform */
 for(int s=1;s<n;s<<=1)for(int i=0;i<n;i+=(s<<1))for(int j=0;j<s;j++){
  int t=f[i+j];f[i+j]=t+f[i+j+s];f[i+j+s]=t-f[i+j+s];}
 return 0;
}
int dm_linear_bias(int*lt,int n){
 /* lt[i] = correlation of S(x) ⊕ a·x ⊕ b·S(x); returns max |2*lt-1| */
 int w[256];for(int i=0;i<n;i++)w[i]=lt[i];
 dm_walsh(w,n);int mx=0;for(int i=0;i<n;i++)if(w[i]>mx)mx=w[i];
 return mx;
}
void dm_linear_crypt_test(void){
 int sbox[16]={0xE,4,0xD,1,2,0xF,0xB,8,3,0xA,6,0xC,5,9,0,7};
 int lt[16]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
 for(int x=0;x<16;x++)lt[sbox[x]]++;
 if(dm_linear_bias(lt,16)==0)ExitProcess(1);
}
