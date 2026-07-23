#include "../include/leviathan.h"
/* replay_buffer.c — prioritized experience replay.
 * Sampler weights transitions by |TD-error|. Used by any RL controller. */
typedef struct{float*p;int s,a;float r;float*ns;int done;}transition;
typedef struct{transition*buf;float*pri;int cap,size;float alpha;float total;}replay;
void lv_replay_init(replay*r,int cap){r->buf=malloc(cap*sizeof(transition));r->pri=malloc(cap*sizeof(float));r->cap=cap;r->size=0;r->alpha=0.6f;r->total=0;}
void lv_replay_push(replay*r,transition t){int i=r->size<r->cap?r->size++:rand()%r->cap;r->buf[i]=t;r->pri[i]=r->total>0?r->total/r->size:1.0f;r->total+=r->pri[i];}
void lv_replay_sample(replay*r,transition*out,int k){/* prioritized sample via inverse CDF */
 float sum=r->total;if(!sum){for(int i=0;i<k;i++)out[i]=r->buf[rand()%r->size];return;}
 for(int i=0;i<k;i++){float u=((float)rand()/RAND_MAX)*sum;float acc=0;int j=0;
  while(j<r->size&&acc<r->pri[j])acc+=r->pri[j++];
  out[i]=r->buf[j-1];
 }
}
void lv_replay_update(replay*r,int i,float td){r->total-=r->pri[i];r->pri[i]=powf(fabsf(td)+1e-6f,r->alpha);r->total+=r->pri[i];}
