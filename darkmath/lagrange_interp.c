#include "../include/leviathan.h"
/* lagrange_interp.c — Lagrange polynomial interpolation.
 * Reconstructs f(x) from (x_i, y_i) pairs over a prime field. */
typedef struct{u64 x,y;}pt;
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
u64 dm_lagrange_eval(const pt*pts,u32 n,u64 xi,u64 p){
 u64 y=0;
 for(u32 i=0;i<n;i++){
  u64 num=1,den=1;
  for(u32 j=0;j<n;j++){if(i==j)continue;
   num=dm_mulmod(num,(xi-pnts[j].x+p)%p,p);
   den=dm_mulmod(den,(pnts[i].x-pnts[j].x+p)%p,p);}
  u64 inv=dm_powmod(den,p-2,p);
  y=(y+dm_mulmod(dm_mulmod(pts[i].y,num,p),inv,p))%p;
 }
 return y;
}
void dm_lagrange_interp_test(void){pt pts[]={{1,1},{2,4},{3,9}};if(dm_lagrange_eval(pts,3,5,1000000007)!=25)ExitProcess(1);}
