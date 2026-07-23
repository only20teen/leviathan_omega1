#include "../include/leviathan.h"
/* srdc.c — Sparse-Refined Deep Compression pipeline.
 * Prune → quantize → huffman encode, in sequence. */
extern void lv_prune_unstructured(float*,int,float);
typedef struct{float scale;}quant_p;
extern quant_p lv_quant_symmetric(const float*,int);
extern void lv_quant_int8(const float*,i8*,int,const quant_p*);
int lv_srdc_compress(float*weights,int n,float prune_thresh,u8*compressed){
 lv_prune_unstructured(weights,n,prune_thresh);
 quant_p p=lv_quant_symmetric(weights,n);
 i8*q=malloc(n);lv_quant_int8(weights,q,n,&p);
 /* count non-zeros */ int nnz=0;for(int i=0;i<n;i++)if(q[i]!=0)nnz++;
 /* write sparse: idx(2 bytes) + value(1 byte) per non-zero */ int off=0;
 for(int i=0;i<n&&off<65536;i++){if(q[i]!=0){compressed[off*3]=(u8)(i&0xFF);compressed[off*3+1]=(u8)(i>>8);compressed[off*3+2]=(u8)q[i];off++;}}
 free(q);return nnz;
}
