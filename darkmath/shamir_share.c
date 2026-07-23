#include "../include/leviathan.h"
/* shamir_share.c — Shamir's Secret Sharing over prime field Z_p.
 * Splits secret s into n shares, any k reconstruct. Used to shard
 * env_key_chacha keys so no single captured share reveals the key. */
#define DM_SS_P 2147483647u
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
typedef struct{u64 x,y;}ss_pt;
void dm_shamir_split(u64 secret,int k,int n,ss_pt*out){
 /* pick random coeffs c[0]=secret, c[1..k-1]=rand */
 u64 c[16];c[0]=secret;srand(__rdtsc());
 for(int i=1;i<k;i++)c[i]=rand()%DM_SS_P;
 for(int i=0;i<n;i++){u64 x=i+1,y=0;
  for(int j=0;j<k;j++)y=(dm_mulmod(y?y:1,x,DM_SS_P)+c[j])%DM_SS_P;
  out[i].x=x;out[i].y=y;}
}
u64 dm_shamir_recover(const ss_pt*sh,int k){
 u64 secret=0;
 for(int i=0;i<k;i++){u64 num=1,den=1;
  for(int j=0;j<k;j++){if(i==j)continue;
   num=dm_mulmod(num,(DM_SS_P-sh[j].x)%DM_SS_P,DM_SS_P);
   den=dm_mulmod(den,(sh[i].x+DM_SS_P-sh[j].x)%DM_SS_P,DM_SS_P);}
  u64 inv=dm_powmod(den,DM_SS_P-2,DM_SS_P);
  secret=(secret+dm_mulmod(dm_mulmod(sh[i].y,num,DM_SS_P),inv,DM_SS_P))%DM_SS_P;
 }
 return secret;
}
void dm_shamir_share_test(void){ss_pt sh[5];u64 s=123456789;
 dm_shamir_split(s,3,5,sh);if(dm_shamir_recover(sh,3)!=s)ExitProcess(1);
 /* wrong subset still works since SSS is threshold */
 ss_pt sh3[3]={sh[0],sh[2],sh[4]};if(dm_shamir_recover(sh3,3)!=s)ExitProcess(1);}
