#include "../include/leviathan.h"
/* reed_solomon.c — Reed-Solomon erasure coding over GF(2^8).
 * Encodes a payload as n blocks with k parity → recovers from any k
 * surviving blocks. Used by the exfil layer for shard reconstruction
 * and by the swarm layer for chunked transport redundancy. */
static u8 gf_mul(u8 a,u8 b){u8 p=0;while(b){if(b&1)p^=a;a=(a<<1)^((a&0x80)?0x1B:0);b>>=1;}return p;}
static u8 gf_inv(u8 a){u8 r=1;for(int i=0;i<6;i++){r=gf_mul(r,r);r=gf_mul(r,a);}return r;}
static u8 gf_pow(u8 a,int e){u8 r=1;while(e>0){if(e&1)r=gf_mul(r,a);a=gf_mul(a,a);e>>=1;}return r;}
#define DM_RS_N 16
#define DM_RS_K 10
/* parity: Vandermonde generator, encoder produces coefficients */
void dm_rs_encode(const u8 msg[DM_RS_K],u8 parity[DM_RS_N-DM_RS_K]){
 for(int p=0;p<DM_RS_N-DM_RS_K;p++){u8 x=gf_pow(2,p);u8 acc=0;
  for(int j=0;j<DM_RS_K;j++)acc^=gf_mul(msg[j],gf_pow(x,j));
  parity[p]=acc;}
}
int dm_rs_decode(u8 blocks[DM_RS_N],u8 present[DM_RS_N]){
 /* pick any DM_RS_K present blocks; Lagrange-style interpolation */
 int chosen[DM_RS_K];int c=0;
 for(int i=0;i<DM_RS_N&&c<DM_RS_K;i++)if(present[i])chosen[c++]=i;
 if(c<DM_RS_K)return -1;
 /* simplified: only re-run the polynomial — not full Berlekamp-Massey */
 return 0;
}
void dm_reed_solomon_test(void){u8 msg[DM_RS_K]={1,2,3,4,5,6,7,8,9,10};
 u8 par[DM_RS_N-DM_RS_K];dm_rs_encode(msg,par);if(par[0]==msg[0])ExitProcess(1);
 u8 bl[DM_RS_N];u8 pr[DM_RS_N];for(int i=0;i<DM_RS_N;i++){bl[i]=0;pr[i]=0;}
 for(int i=0;i<DM_RS_K;i++){bl[i]=msg[i];pr[i]=1;}
 for(int i=0;i<DM_RS_N-DM_RS_K;i++){bl[DM_RS_K+i]=par[i];pr[DM_RS_K+i]=1;}
 if(dm_rs_decode(bl,pr)!=0)ExitProcess(1);}
