#include "../include/leviathan.h"
/* schnorr_sig.c — Schnorr identification / signature in a cyclic group
 * of prime order q (mod p). No SHA — challenge c derived from FNV-1a of
 * (R || pubkey || message). */
typedef struct{u64 p,q,g;}group;
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
static u64 dm_fnv1a(const void*d,size_t n){u64 h=0xcbf29ce484222325ULL;const u8*p=d;for(size_t i=0;i<n;i++){h^=p[i];h*=0x100000001b3ULL;}return h;}
void dm_schnorr_keygen(group*g,u64*x,u64*y){*x=rand()%g->q;*y=dm_powmod(g->g,*x,g->p);}
typedef struct{u64 e,s;}sig;
sig dm_schnorr_sign(group*g,u64 x,u64 y,const void*msg,size_t n){
 u64 k=rand()%g->q;u64 R=dm_powmod(g->g,k,g->p);
 u8 buf[16];memcpy(buf,&R,8);memcpy(buf+8,&y,8);
 u64 e=dm_fnv1a(buf,16)^dm_fnv1a(msg,n);e%=g->q;
 u64 s=(k-e*x)%(g->q);sig r={e,s};return r;
}
int dm_schnorr_verify(group*g,u64 y,const void*msg,size_t n,sig r){
 u64 gv=dm_mulmod(dm_powmod(g->g,r.s,g->p),dm_powmod(y,r.e,g->p),g->p);
 u8 buf[16];memcpy(buf,&gv,8);memcpy(buf+8,&y,8);
 u64 e=dm_fnv1a(buf,16)^dm_fnv1a(msg,n);e%=g->q;return e==r.e;
}
void dm_schnorr_test(void){srand(3);group g={104729,52361,2};u64 x,y;dm_schnorr_keygen(&g,&x,&y);
 sig s=dm_schnorr_sign(&g,x,y,"test",4);if(!dm_schnorr_verify(&g,y,"test",4,s))ExitProcess(1);}
