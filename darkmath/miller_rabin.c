#include "../include/leviathan.h"
/* miller_rabin.c — probabilistic primality test, deterministic for n < 3.3e24
 * Uses deterministic witness set {2,3,5,7,11,13,17,19,23,29,31,37}. */
static u64 dm_mulmod(u64 a,u64 b,u64 m){
 u64 r=0;a%=m;while(b){if(b&1)r=(r+a)%m;a=(a+a)%m;b>>=1;}return r;
}
static u64 dm_powmod(u64 a,u64 d,u64 m){
 u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;
}
int dm_is_prime(u64 n){
 if(n<2)return 0;if(n<4)return 1;if(!(n&1))return 0;
 u64 d=n-1;int s=0;while(!(d&1)){d>>=1;s++;}
 u64 w[]={2,3,5,7,11,13,17,19,23,29,31,37};
 for(int i=0;i<12;i++){if(w[i]>=n)break;
  u64 x=dm_powmod(w[i],d,n);if(x==1||x==n-1)continue;
  int c=0;for(int j=0;j<s-1;j++){x=dm_mulmod(x,x,n);if(x==n-1){c=1;break;}}
  if(!c)return 0;
 }
 return 1;
}
void dm_miller_rabin_test(void){if(!dm_is_prime(104729))ExitProcess(1);if(dm_is_prime(104730))ExitProcess(1);}
