#include "../include/leviathan.h"
/* pollard_rho_factor.c — Pollard rho integer factorization with Brent's
 * accumulator. Useful for cracking small RSA moduli / weak primes. */
static u64 dm_abs_sub(u64 a,u64 b){return a>b?a-b:b-a;}
static u64 dm_gcd(u64 a,u64 b){while(b){u64 t=a%b;a=b;b=t;}return a;}
u64 dm_pollard_rho(u64 n){
 if(!(n&1))return 2;
 u64 x=rand(),y=x,c=rand()%(n-2)+1,d=1;u64 q=1,ys=0;u32 m=128;
 while(d==1){x=(x*x+c)%n;y=(y*y+c)%n;y=(y*y+c)%n;
  u64 diff=dm_abs_sub(x,y);q=dm_mulmod(q,diff,n);if(!q)break;
  if(--m==0){d=dm_gcd(q,n);if(d==1){ys=y;m=128;}}
 }
 if(d==n){do{x=(x*x+c)%n;u64 diff=dm_abs_sub(x,ys);d=dm_gcd(diff,n);}while(d==1);}
 return d;
}
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
void dm_pollard_rho_factor_test(void){srand(42);if(dm_pollard_rho(8051)!=97&&dm_pollard_rho(8051)!=83)ExitProcess(1);}
