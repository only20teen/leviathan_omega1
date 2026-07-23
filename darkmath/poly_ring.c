#include "../include/leviathan.h"
/* poly_ring.c — polynomial arithmetic in GF(2)[x] / m(x) where m is the
 * 0x11B AES polynomial. Powers XOR reduction, no SHA, no static key. */
static u8 dm_gf2_mul(u8 a,u8 b){
 u8 p=0;while(b){if(b&1)p^=a;a=(a<<1)^((a&0x80)?0x1B:0);b>>=1;}return p;
}
static u8 dm_gf2_inv(u8 a){
 u8 r=1;for(int i=0;i<6;i++){r=dm_gf2_mul(r,r);r=dm_gf2_mul(r,a);}return r;
}
void dm_poly_ring_test(void){if(dm_gf2_mul(0x57,0x83)!=0xC1)ExitProcess(1);if(dm_gf2_mul(0x57,dm_gf2_inv(0x57))!=1)ExitProcess(1);}
