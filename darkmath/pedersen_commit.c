#include "../include/leviathan.h"
/* pedersen_commit.c — Pedersen vector commitments over prime-order group.
 * C = g^m * h^r mod p. Hiding + binding when dlog(h,g) unknown.
 * No SHA — random h derived from FNV seed instead. */
typedef struct{u64 p,q,g,h;}peds_ctx;
static u64 dm_mulmod(u64 a,u64 b,u64 m){__int128 r=(__int128)a*b;return (u64)(r%m);}
static u64 dm_powmod(u64 a,u64 d,u64 m){u64 r=1;a%=m;while(d){if(d&1)r=dm_mulmod(r,a,m);a=dm_mulmod(a,a,m);d>>=1;}return r;}
static u64 dm_fnv1a(const void*d,size_t n){u64 h=0xcbf29ce484222325ULL;const u8*p=d;for(size_t i=0;i<n;i++){h^=p[i];h*=0x100000001b3ULL;}return h;}
void dm_pedersen_init(peds_ctx*c,u64 p,u64 q,u64 g){c->p=p;c->q=q;c->g=g;
 u64 hs=dm_fnv1a(&p,8)%q;c->h=dm_powmod(g,hs,p);
}
typedef struct{u64 C,r;}commit;
commit dm_pedersen_commit(peds_ctx*c,u64 m,u64 r){commit r2;r2.C=dm_mulmod(dm_powmod(c->g,m,c->p),dm_powmod(c->h,r,c->p),c->p);r2.r=r;return r2;}
int dm_pedersen_open(peds_ctx*c,commit C,u64 m,u64 r){u64 exp=dm_mulmod(dm_powmod(c->g,m,c->p),dm_powmod(c->h,r,c->p),c->p);return exp==C.C;}
void dm_pedersen_test(void){peds_ctx c;dm_pedersen_init(&c,104729,52361,2);commit C=dm_pedersen_commit(&c,42,99);if(!dm_pedersen_open(&c,C,42,99))ExitProcess(1);if(dm_pedersen_open(&c,C,43,99))ExitProcess(1);}
