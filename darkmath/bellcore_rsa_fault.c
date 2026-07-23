#include "../include/leviathan.h"
/* bellcore_rsa_fault.c — Bellcore fault attack on RSA-CRT signatures.
 * If a fault corrupts one CRT half (s_p or s_q), the resulting signature
 * s' fails mod p but passes mod q. gcd(s'^e - h, N) = q → factors N.
 * Reference: Boneh-DeMillo-Lipton 1997. */
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
static u64 dm_gcd(u64 a,u64 b){while(b){u64 t=a%b;a=b;b=t;}return a;}
u64 dm_bellcore_factor(u64 N,u64 e,u64 h,u64 s_faulty){
 /* s_faulty^e - h ≡ 0 mod q but not mod p → gcd(s^e - h, N) = q */
 u64 se=dm_powmod(s_faulty,e,N);
 u64 diff=(se>=h)?(se-h):(N-h+se);
 return dm_gcd(diff,N);
}
void dm_bellcore_test(void){
 u64 p=61,q=53,N=p*q,e=17,h=0x123;
 u64 good=dm_powmod(h,dm_powmod(e,-1,p-1),p);
 u64 s_faulty=good+5;
 if(dm_bellcore_factor(N,e,h,s_faulty)!=p&&dm_bellcore_factor(N,e,h,s_faulty)!=q)ExitProcess(1);
}
