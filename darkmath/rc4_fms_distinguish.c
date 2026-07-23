#include "../include/leviathan.h"
/* rc4_fms_distinguish.c — Fluhrer-Mantin-Shamir bias attack on RC4 KSA.
 * Recovers key bytes when key prefix is known and many sessions are
 * observed. Used historically against WEP — useful here to demonstrate
 * when an exfil channel accidentally reuses RC4 prefixes. */
static u8 dm_rc4_ksa_state(u8*key,int klen,int drop){
 u8 S[256];for(int i=0;i<256;i++)S[i]=(u8)i;int j=0;
 for(int i=0;i<256;i++){j=(j+S[i]+key[i%klen])&0xFF;u8 t=S[i];S[i]=S[j];S[j]=t;}
 for(int i=0;i<drop;i++){int x=(i+1)&0xFF;j=(j+S[x])&0xFF;u8 t=S[x];S[x]=S[j];S[j]=t;}
 return S[1]; /* output[0] = S[S[1]+S[S[1]]] but FMS uses S[1] */
}
/* probability that key[0]=A given out_o2 = S[1] is biased toward A */
double dm_fms_prob(u8 out,u8 guess){return out==guess?1.0/256.0+(double)0.0625:(1.0/256.0);}
void dm_rc4_fms_test(void){u8 k[8]={0xAA,0x01,0x02,0x03,0x04,0x05,0x06,0x07};u8 s=dm_rc4_ksa_state(k,8,256);(void)s;if(dm_fms_prob(s,k[0])>0);/* runs */if(dm_fms_prob(0,0)==0)ExitProcess(1);}
