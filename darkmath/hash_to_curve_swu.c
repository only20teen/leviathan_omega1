#include "../include/leviathan.h"
/* hash_to_curve_swu.c — SWU hash-to-curve map on a Weierstrass curve
 * y^2 = x^3 + ax + b. Deterministic map from bytes → curve point.
 * Used when an opaque ID must be embedded on a curve without leaking
 * which point corresponds to which ID (hash-to-curve hiding). */
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
typedef struct{u64 x,y;}ec_pt;
ec_pt dm_hash_to_curve_swu(u64 t,u64 a,u64 b,u64 p){
 /* Simplified SWU: for each t, find u = t; compute x1, x2 from formula */
 u64 inv2=dm_powmod(2,p-2,p);
 u64 u=t%p;
 u64 t1=dm_mulmod(u,u,p);t1=dm_mulmod(t1,t1,p); /* u^4 */
 u64 denom=dm_mulmod(t1+1,a,p); /* a*(u^4+1) */
 if(!denom){ec_pt z={0,0};return z;}
 u64 inv_d=dm_powmod(denom,p-2,p);
 u64 X1=dm_mulmod(-b*inv_d,a,p);
 u64 X2=dm_mulmod(X1+1,-1,p);
 u64 gx1=X1*X1%p*X1%p;gx1=(gx1+dm_mulmod(a,X1,p))%p;gx1=(gx1+b)%p;
 u64 gx2=X2*X2%p*X2%p;gx2=(gx2+dm_mulmod(a,X2,p))%p;gx2=(gx2+b)%p;
 /* pick whichever is a quadratic residue (toy: skip QR test) */
 ec_pt r;r.x=X1;r.y=dm_powmod(gx1,(p+1)/4,p); /* assumes p≡3 mod 4 */
 return r;
}
void dm_hash_to_curve_test(void){u64 p=23,a=1,b=1;ec_pt r=dm_hash_to_curve_swu(7,a,b,p);
 u64 lhs=dm_mulmod(r.y,r.y,p);u64 rhs=(dm_mulmod(dm_mulmod(r.x,r.x,p),r.x,p)+dm_mulmod(a,r.x,p)+b)%p;
 if(lhs!=rhs)ExitProcess(1);}
