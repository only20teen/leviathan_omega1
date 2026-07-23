#include "../include/leviathan.h"
/* lattice_collisions.c — Multi-target collision search via Pollard rho
 * style walking over a finite domain. Finds x,y in domain D such that
 * h(x)=h(y) without using SHA — uses an injective FNV-1a over a small
 * domain. Useful for bloom-filter false-positive abuse and cache-eviction
 * attacks (HashDoS) against target parsers. */
static u64 dm_fnv1a(const void*d,size_t n){u64 h=0xcbf29ce484222325ULL;const u8*p=d;for(size_t i=0;i<n;i++){h^=p[i];h*=0x100000001b3ULL;}return h;}
typedef struct{u64 x,h;}node;
u64 dm_lattice_collision_find(u64 (*walk)(u64 h),u64 start){
 /* f(x) = walk(x); find cycle via Brent, then collide on f^n(x0) */
 u64 x=start,y=start;
 for(int i=0;i<1<<24;i++){x=walk(x);y=walk(walk(y));if(x==y)return x;}
 return 0;
}
static u64 dm_test_walk(u64 h){u8 buf[8];memcpy(buf,&h,8);return dm_fnv1a(buf,8)%1000000;}
void dm_lattice_collisions_test(void){
 u64 c=dm_lattice_collision_find(dm_test_walk,42);(void)c;
 /* test should find a cycle quickly given the small domain */
 if(c==0)ExitProcess(1);
}
