#include "../include/leviathan.h"
/* pollard_rho_dlog.c — Pollard rho for discrete logarithm in cyclic group.
 * Computes a = log_g h mod p using Floyd's cycle-finding. Memoryless,
 * ~sqrt(q) expected ops. */
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
static void step(u64 g,u64 h,u64 p,u64 q,u64*px,u64*pa,u64*pb){
 u64 x=*px,a=*pa,b=*pb;switch(x%3){
  case 0:x=dm_mulmod(x,x,p);a=(a*2)%q;b=(b*2)%q;break;
  case 1:x=dm_mulmod(x,g,p);a=(a+1)%q;break;
  case 2:x=dm_mulmod(x,h,p);b=(b+1)%q;break;}
 *px=x;*pa=a;*pb=b;
}
i64 dm_pollard_rho_dlog(u64 g,u64 h,u64 p,u64 q){
 u64 tx=1,ta=0,tb=0,hx=1,ha=0,hb=0;
 for(int i=0;i<(1<<24);i++){
  step(g,h,p,q,&tx,&ta,&tb);
  step(g,h,p,q,&hx,&ha,&hb);step(g,h,p,q,&hx,&ha,&hb); /* hare 2x */
  if(tx==hx){u64 r=(ta-ha)%q;if(!r)return -1;
   u64 inv=dm_powmod(r,q-2,q);return (i64)dm_mulmod(hb,inv,q);}
 }
 return -1;
}
void dm_pollard_rho_dlog_test(void){u64 p=233,g=2;if(dm_pollard_rho_dlog(g,dm_powmod(g,3,p),p,p-1)!=3)ExitProcess(1);}
