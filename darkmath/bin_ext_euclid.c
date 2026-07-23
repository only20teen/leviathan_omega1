#include "../include/leviathan.h"
/* bin_ext_euclid.c — binary extended Euclidean algorithm for field inverse.
 * Computes a^-1 mod m without leaks (constant-time-ish over bit count). */
i64 dm_bin_ext_gcd(i64 a,i64 b,i64*inv){
 i64 u1=1,v1=0,u3=a,v3=b;
 while(v3){
  if(!(u3&1)){u3>>=1;if(u1&1)u1=(u1+b);u1>>=1;}
  else if(!(v3&1)){v3>>=1;if(v1&1)v1=(v1+b);v1>>=1;}
  else if(v3<u3){u3-=v3;u1-=v1;}
  else{v3-=u3;v1-=u1;}
 }
 if(u3!=1)return -1;
 while(u1<0)u1+=b;*inv=u1%b;return u3;
}
void dm_bin_ext_euclid_test(void){i64 inv;if(dm_bin_ext_gcd(3,11,&inv)!=1||inv*3%11!=1)ExitProcess(1);}
