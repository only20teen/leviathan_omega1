#include "../include/leviathan.h"
/* batched_stream.c — continuous batching scheduler.
 * Holds requests in a queue, fills batches up to capacity, dispatches
 * to inference kernel, returns outputs in submission order. */
typedef struct{float*input;float*output;int dim;int done;}infer_req;
typedef struct{infer_req*queue;int cap;int head;int tail;int n_pending;int max_batch;}batch_ctx;
void lv_batch_init(batch_ctx*ctx,int cap,int max_batch){ctx->queue=malloc(cap*sizeof(infer_req));ctx->cap=cap;ctx->head=0;ctx->tail=0;ctx->n_pending=0;ctx->max_batch=max_batch;}
int lv_batch_push(batch_ctx*ctx,infer_req r){if(ctx->n_pending>=ctx->cap)return -1;ctx->queue[ctx->tail]=r;ctx->tail=(ctx->tail+1)%ctx->cap;ctx->n_pending++;return 0;}
int lv_batch_drain(batch_ctx*ctx,void(*infer)(float*const*,float*const*,int*,int)){
 int n=ctx->n_pending<ctx->max_batch?ctx->n_pending:ctx->max_batch;if(!n)return 0;
 /* gather inputs */ float**in=malloc(n*sizeof(float*));int*dims=malloc(n*sizeof(int));
 for(int i=0;i<n;i++){infer_req*r=&ctx->queue[(ctx->head+i)%ctx->cap];in[i]=r->input;dims[i]=r->dim;}
 float**out=malloc(n*sizeof(float*));for(int i=0;i<n;i++)out[i]=ctx->queue[(ctx->head+i)%ctx->cap].output;
 infer(in,out,dims,n);
 /* mark done, advance head */ for(int i=0;i<n;i++){ctx->queue[(ctx->head+i)%ctx->cap].done=1;ctx->head=(ctx->head+1)%ctx->cap;ctx->n_pending--;}
 free(in);free(out);free(dims);return n;
}
