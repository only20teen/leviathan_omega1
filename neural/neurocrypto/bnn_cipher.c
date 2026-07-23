#include "../include/leviathan.h"
/* bnn_cipher.c — BinNN-stream cipher.
 * Binary neural net (-1/+1 weights) generates a keystream XORed with
 * plaintext. Synchronized via TPM key exchange. */
static int bnn_w[1024];
static int bnn_state[32];
void lv_bnn_init(const u8*key,int key_bytes){int bi=0;for(int i=0;i<1024;i++){bnn_w[i]=key[bi/8]&(1<<(bi%8))?1:-1;bi++;}
 for(int i=0;i<32;i++)bnn_state[i]=0;}
u8 lv_bnn_next(void){u8 out=0;for(int b=0;b<8;b++){
  int sum=0;for(int i=0;i<32;i++)sum+=bnn_w[b*32+i]*bnn_state[i];
  int bit=(sum>0)?1:0;out|=bit<<b;
  /* rotate state */ int t=bnn_state[31];for(int i=31;i>0;i--)bnn_state[i]=bnn_state[i-1];bnn_state[0]=bit?1:-1;}
 return out;
}
