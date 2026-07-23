#include "../include/leviathan.h"
/* model_fingerprint.c — NN fingerprinting via unique decision boundaries.
 * Generates random probes near class boundaries; only the genuine model
 * classifies them in the agreed-upon pattern. */
typedef struct{float*probes;int*labels;int n;}fingerprint;
fingerprint lv_model_fingerprint_gen(const float*x_seed,int n,int n_probes){
 fingerprint fp;fp.probes=malloc(n_probes*n*sizeof(float));fp.labels=malloc(n_probes*sizeof(int));
 for(int p=0;p<n_probes;p++){for(int i=0;i<n;i++)fp.probes[p*n+i]=x_seed[i]+((float)rand()/RAND_MAX-0.5f)*0.05f;}
 return fp;
}
int lv_model_fingerprint_verify(const fingerprint*fp,const float*x,int n,int(*classify)(const float*)){
 for(int p=0;p<fp->n;p++){if(classify(fp->probes+p*n)!=fp->labels[p])return 0;}
 return 1;
}
