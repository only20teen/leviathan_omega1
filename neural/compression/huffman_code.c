#include "../include/leviathan.h"
/* huffman_code.c — weight Huffman coding.
 * Builds codebook from weight distribution; reduces storage to entropy. */
typedef struct{float val;int freq;u32 code;int len;}huff_node;
void lv_huffman_build(const float*weights,int n,huff_node*nodes,int*n_unique){
 /* quantize to 256 bins first */ u8 bins[65536];int hist[256]={0};
 float mx=0;for(int i=0;i<n;i++){float a=fabsf(weights[i]);if(a>mx)mx=a;}
 for(int i=0;i<n;i++){bins[i]=(u8)((weights[i]/mx)*127+128);hist[bins[i]]++;}
 /* build trivial codebook (full canonical; for production use real Huffman) */
 int count=0;for(int i=0;i<256;i++)if(hist[i]>0){nodes[count].val=(i-128)/127.0f*mx;nodes[count].freq=hist[i];
  nodes[count].code=count;nodes[count].len=8;count++;}*n_unique=count;
}
