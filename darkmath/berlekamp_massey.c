#include "../include/leviathan.h"
/* berlekamp_massey.c — Berlekamp-Massey algorithm for finding the shortest
 * LFSR that produces a given bitstream. Recovers LFSR polynomial from
 * captured keystream → predicts future bits / breaks stream ciphers
 * with low linear complexity. */
static int gf2_mul_mod(u8 a,u8 b){u8 p=0;while(b){if(b&1)p^=a;a<<=1;b>>=1;}return p;}
int dm_berlekamp_massey(const u8*seq,int n,u8*conn){
 int L=0,m=1,i=0;u8 b=1;u8 c[256]={0};u8 t[256]={0};c[0]=1;
 u8 bb[256]={0};bb[0]=1;
 while(i<n){
  u8 d=seq[i];
  for(int j=1;j<=L;j++)d^=gf2_mul_mod(c[j],seq[i-j]);
  if(d==0){m++;}
  else if(2*L<=i){
   for(int j=0;j<256;j++)t[j]=c[j];
   for(int j=0;j<256-m;j++)c[j+m]^=bb[j];
   for(int j=0;j<256;j++)bb[j]=t[j];
   L=i+1-L;m=1;b=d;
  }else{
   for(int j=0;j<256-m;j++)c[j+m]^=bb[j];m++;
  }
  i++;
 }
 for(int j=0;j<=L;j++)conn[j]=c[j];
 return L;
}
void dm_berlekamp_massey_test(void){
 /* LFSR x^3+x+1 produces: 1,0,1,1,1,0,1,0,... */u8 seq[8]={1,0,1,1,1,0,1,0};
 u8 c[256];int L=dm_berlekamp_massey(seq,8,c);if(L!=3)ExitProcess(1);
}
