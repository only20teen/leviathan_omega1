#include "../include/leviathan.h"
/* tonelli_shanks.c — modular square root modulo prime p.
 * Finds x such that x^2 ≡ n (mod p), p prime. */
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=(__int128)r*a%m;a=(__int128)a*a%m;d>>=1;}return r;}
i64 dm_tonelli_shanks(u64 n,u64 p){
 if(dm_powmod(n,(p-1)/2,p)!=1)return -1; /* non-residue */
 u64 q=p-1;int s=0;while(!(q&1)){q>>=1;s++;}
 if(s==1)return dm_powmod(n,(p+1)/4,p);
 u64 z=2;while(dm_powmod(z,(p-1)/2,p)!=p-1)z++;
 u64 m=s,c=dm_powmod(z,q,p),t=dm_powmod(n,q,p),r=dm_powmod(n,(q+1)/2,p);
 while(t!=1){u64 i=0,t2=t;while(t2!=1){t2=(__int128)t2*t2%p;i++;if(i==m)return -1;}
  u64 b=dm_powmod(c,1ULL<<(m-i-1),p);r=(__int128)r*b%p;b=(__int128)b*b%p;m=i;c=b;t=(__int128)t*b%p;}
 return (i64)r;
}
void dm_tonelli_shanks_test(void){i64 r=dm_tonelli_shanks(2,7);if(r!=-1&&(u64)(r*r%7)!=2)ExitProcess(1);}
