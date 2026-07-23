#include "../include/leviathan.h"
/* sparse_inference.c — CSR-block sparse inference.
 * For pruned models; only stores non-zero weights. */
typedef struct{int*rows;int*cols;float*vals;int nnz;int rows_dim;}sparse_w;
void lv_sparse_dense(const sparse_w*s,const float*x,float*out,int out_dim){
 for(int o=0;o<out_dim;o++)out[o]=0;
 for(int i=0;i<s->nnz;i++)out[s->cols[i]]+=s->vals[i]*x[s->rows[i]];
}
