#include "../include/leviathan.h"
/* tpm.c — Tree Parity Machine key exchange (Kanter-Verter 2002).
 * Two parties hold identical TPMs with random weights; synchronize via
 * mutual learning → shared key emerges in the weight signs. */
#define TPM_K 100 /* hidden units */
#define TPM_N 3  /* inputs per hidden */
static int tpm_w[TPM_K][TPM_N]; /* weights in {-1,0,+1} */
static int tpm_sigma(int*inputs){ /* output = product of hidden signs */
 int prod=1;for(int k=0;k<TPM_K;k++){int h=0;for(int n=0;n<TPM_N;n++)h+=tpm_w[k][n]*inputs[k*TPM_N+n];
  prod*=(h>0?1:-1);}return prod;}
void tpm_train_step(int*inputs,int my_output,int teacher_output){
 if(my_output==teacher_output){/* update only when outputs match */
  for(int k=0;k<TPM_K;k++){int h=0;for(int n=0;n<TPM_N;n++)h+=tpm_w[k][n]*inputs[k*TPM_N+n];
   int sig=(h>0?1:-1);if(sig==my_output)for(int n=0;n<TPM_N;n++){tpm_w[k][n]+=teacher_output*inputs[k*TPM_N+n];
    if(tpm_w[k][n]>L)tpm_w[k][n]=L;if(tpm_w[k][n]<-L)tpm_w[k][n]=-L;}}}
}
void tpm_init(int L_val){L=L_val;for(int k=0;k<TPM_K;k++)for(int n=0;n<TPM_N;n++)tpm_w[k][n]=rand()%3-1;}
static int L=3;
void tpm_extract_key(u8*key,int key_bytes){int bi=0;for(int k=0;k<TPM_K&&bi<key_bytes*8;k++)
  for(int n=0;n<TPM_N&&bi<key_bytes*8;n++){key[bi/8]|=((tpm_w[k][n]>0?1:0)<<(bi%8));bi++;}}
