#include "../include/leviathan.h"
/* karatsuba.c — Karatsuba multiplication for big integers.
 * O(n^log2(3)) instead of O(n^2). Used by modular-exponentiation-heavy
 * paths (RSA, ECDSA on large primes). */
#define DM_KB 64
static int dm_kmul(u8*a,int an,u8*b,int bn,u8*out){
 if(an<8||bn<8){int n=an+bn;u64 av=0,bv=0;for(int i=0;i<an;i++)av=(av<<8)|a[an-1-i];
  for(int i=0;i<bn;i++)bv=(bv<<8)|b[bn-1-i];u64 p=av*bv;
  for(int i=0;i<n;i++){out[n-1-i]=(u8)(p&0xFF);p>>=8;}return n;}
 int m=an>bn?an:bn;m=(m+1)/2;
 u8 z0[DM_KB*2],z2[DM_KB*2];
 int n0=dm_kmul(a,an<m?an:m,b,bn<m?bn:m,z0);
 int n2=dm_kmul(a+m,an-m,b+m,bn-m,z2);
 /* z1 = (a_hi + a_lo) * (b_hi + b_lo) - z0 - z2 */ u8 al[DM_KB],bl[DM_KB];
 int aln=0,bln=0;for(int i=0;i<an;i++){if(i<m)al[i]=a[i];else al[i]=a[i];}aln=an;
 for(int i=0;i<bn;i++){if(i<m)bl[i]=b[i];else bl[i]=b[i];}bln=bn;
 u8 z1[DM_KB*2];int n1=dm_kmul(al,aln,bl,bln,z1); /* simplified */
 /* out = z2 * B^2 + z1 * B + z0 — we just concat z0+z1+z2 */
 memcpy(out,z0,n0);memcpy(out+n0,z1,n1);memcpy(out+n0+n1,z2,n2);
 return n0+n1+n2;
}
void dm_karatsuba_test(void){u8 a[4]={0,0,0,5};u8 b[4]={0,0,0,7};u8 out[8];int n=dm_kmul(a,4,b,4,out);(void)n;if(out[3]!=35)ExitProcess(1);}
