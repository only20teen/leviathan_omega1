#include "../include/leviathan.h"
#include "../include/crypto.h"
#include <string.h>
static const u64 RC[24]={0x0000000000000001ULL,0x0000000000008082ULL,0x800000000000808AULL,0x8000000080008000ULL,0x000000000000808BULL,0x0000000080000001ULL,0x8000000080008081ULL,0x8000000000008009ULL,0x000000000000008AULL,0x0000000000000088ULL,0x0000000080008009ULL,0x000000008000000AULL,0x000000008000808BULL,0x800000000000008BULL,0x8000000000008089ULL,0x8000000000008003ULL,0x8000000000008002ULL,0x8000000000000080ULL,0x000000000000800AULL,0x800000008000000AULL,0x8000000080008081ULL,0x8000000000008080ULL,0x0000000080000001ULL,0x8000000080008008ULL};
static inline u64 ROT(u64 x,int n){return(x<<n)|(x>>(64-n));}
void keccak_f1600(u64 s[25]){for(int r=0;r<24;r++){u64 C[5],D[5];for(int x=0;x<5;x++)C[x]=s[x]^s[x+5]^s[x+10]^s[x+15]^s[x+20];for(int x=0;x<5;x++)D[x]=C[(x+4)%5]^ROT(C[(x+1)%5],1);for(int x=0;x<5;x++)for(int y=0;y<5;y++)s[x+5*y]^=D[x];u64 B[25];for(int x=0;x<5;x++)for(int y=0;y<5;y++)B[y+5*((2*x+3*y)%5)]=ROT(s[x+5*y],(int[]){0,36,3,41,18,1,44,10,45,2,62,6,43,15,61,28,55,25,21,56,27,20,39,8,14}[x+5*y]);for(int x=0;x<5;x++)for(int y=0;y<5;y++)s[x+5*y]=B[x+5*y]^((~B[(x+1)%5+5*y])&B[(x+2)%5+5*y]);s[0]^=RC[r];}}
void keccak_init(Keccak_Ctx*c,u32 rate){memset(c->state,0,200);c->buf_pos=0;c->rate=rate;}
void sha3_256(u8*i,u32 l,u8*o){Keccak_Ctx c;keccak_init(&c,136);keccak_absorb(&c,i,l);c.buf[c.buf_pos]^=0x06;c.buf[c.rate-1]^=0x80;keccak_f1600(c.state);keccak_squeeze(&c,o,32);}
void sha3_512(u8*i,u32 l,u8*o){Keccak_Ctx c;keccak_init(&c,72);keccak_absorb(&c,i,l);c.buf[c.buf_pos]^=0x06;c.buf[c.rate-1]^=0x80;keccak_f1600(c.state);keccak_squeeze(&c,o,64);}
void keccak_absorb(Keccak_Ctx*c,u8*i,u32 l){while(l>0){u32 sp=c->rate-c->buf_pos,tk=l<sp?l:sp;for(u32 j=0;j<tk;j++)c->buf[c->buf_pos+j]^=i[j];c->buf_pos+=tk;i+=tk;l-=tk;if(c->buf_pos==c->rate){keccak_f1600(c->state);c->buf_pos=0;}}}
void keccak_squeeze(Keccak_Ctx*c,u8*o,u32 l){while(l>0){if(c->buf_pos==c->rate){keccak_f1600(c->state);c->buf_pos=0;}u32 tk=l<(c->rate-c->buf_pos)?l:(c->rate-c->buf_pos);memcpy(o,c->buf+c->buf_pos,tk);c->buf_pos+=tk;o+=tk;l-=tk;}}
void shake256_absorb(Keccak_Ctx*c,u8*i,u32 l){keccak_absorb(c,i,l);}
void shake256_squeeze(Keccak_Ctx*c,u8*o,u32 l){c->buf[c->buf_pos]^=0x1F;c->buf[c->rate-1]^=0x80;keccak_f1600(c->state);c->buf_pos=0;keccak_squeeze(c,o,l);}
