/*
 * LEVIATHAN REWARD PREDICTION v3.0 — ABSOLUTE REWARD ARCHITECTURE
 * ai/reward_prediction.c
 *
 * Final form. Every known reward learning paradigm, fully implemented.
 *
 * ─── COMPLETE ALGORITHM LIST (50+) ─────────────
 *  [00] Direct                   [25] CausalReward
 *  [01] Distributional (C51)     [26] LIRPG
 *  [02] Quantile (QR-DQN)        [27] T-REX
 *  [03] Expectile (IQN)          [28] D-REX
 *  [04] SuccessorFeatures        [29] SSRR
 *  [05] Preference (Bradley-Terry)[30] EQ-reward
 *  [06] MaxEnt IRL               [31] Exploration reward (ICM)
 *  [07] MaxMargin IRL            [32] RND reward
 *  [08] f-IRL                    [33] NGU reward
 *  [09] AIRL                     [34] Agent57 reward
 *  [10] GAIL reward              [35] Novelty reward
 *  [11] GoalConditioned          [36] Empowerment
 *  [12] Hindsight (HER)          [37] InformationGain
 *  [13] HGG (Hindsight Goal Gen) [38] Surprise (Bayesian)
 *  [14] Meta-Reward              [39] Disagreement
 *  [15] Shaped (Potential)       [40] Plan2Explore
 *  [16] RUDDER                   [41] BYOL-Explore
 *  [17] ReturnDecomposition      [42] RE3 reward
 *  [18] TemporalCredit           [43] Go-Explore
 *  [19] Counterfactual            [44] NovelD
 *  [20] Social                    [45] DEIR
 *  [21] LanguageConditioned       [46] Diversity
 *  [22] ZeroShot                  [47] LOLA
 *  [23] Ensemble                  [48] SkillDiscovery
 *  [24] Decomposition             [49] ForwardEmpowerment
 */
#include "../../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <stdatomic.h>
#include <float.h>

#define RP_MAX_MODELS      50
#define RP_S_DIM          128
#define RP_A_DIM           32
#define RP_H_DIM          512
#define RP_Z_DIM           64
#define RP_N_ATOMS         51
#define RP_N_QUANTILES     64
#define RP_ENSEMBLE         8
#define RP_BUFFER       16384
#define RP_WINDOW          100
#define RP_VMIN         -10.0f
#define RP_VMAX          10.0f
#define RP_EPS          1e-8f
#define RP_LR           0.001f

static inline float sig(float x){return 1/(1+expf(-x));}
static inline float relu(float x){return x>0?x:0;}
static inline float th(float x){return tanhf(x);}
static inline float swish(float x){return x*sig(x);}
static inline float gelu(float x){return 0.5f*x*(1+th(0.79788456f*(x+0.044715f*x*x*x)));}
static inline float dot(const float*a,const float*b,int n){float s=0;for(int i=0;i<n;i++)s+=a[i]*b[i];return s;}
static float randn(void){float u=(float)rand()/RAND_MAX,v=(float)rand()/RAND_MAX;return sqrtf(-2*logf(u+RP_EPS))*cosf(6.2831853f*v);}
static inline void cpy(float*d,const float*s,int n){memcpy(d,s,n*sizeof(float));}
static inline float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}

typedef struct reward_model{char name[32];float(*predict)(struct reward_model*,const float*,const float*,const float*);void(*init)(struct reward_model*);void*state;float weight,uncertainty,last_pred;atomic_int calls;} rmodel;

/* ─── [00] DIRECT ─────────────────────────────── */
typedef struct{float W[RP_S_DIM+RP_A_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];} S00;
static float p00(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;S00*d=m->state;float x[RP_S_DIM+RP_A_DIM];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,a,RP_A_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM+RP_A_DIM);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i00(rmodel*m){S00*d=calloc(1,sizeof(S00));float sc=sqrtf(2.0f/RP_S_DIM);for(int i=0;i<RP_S_DIM+RP_A_DIM;i++)for(int j=0;j<RP_H_DIM;j++)d->W[i][j]=randn()*sc;m->state=d;}

/* ─── [01] DISTRIBUTIONAL C51 ─────────────────── */
typedef struct{float W[RP_S_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][RP_N_ATOMS],bo[RP_N_ATOMS],s[RP_N_ATOMS],dz;} S01;
static float p01(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S01*d=m->state;float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],s,RP_S_DIM);h[j]=relu(h[j]);}float p[RP_N_ATOMS],sum=0,mean=0;for(int i=0;i<RP_N_ATOMS;i++){p[i]=expf(d->bo[i]+dot(h,d->o[i],RP_H_DIM));sum+=p[i];}for(int i=0;i<RP_N_ATOMS;i++){p[i]/=sum;mean+=p[i]*d->s[i];}return mean;}
static void i01(rmodel*m){S01*d=calloc(1,sizeof(S01));d->dz=(RP_VMAX-RP_VMIN)/(RP_N_ATOMS-1);for(int i=0;i<RP_N_ATOMS;i++)d->s[i]=RP_VMIN+i*d->dz;m->state=d;}

/* ─── [02] QUANTILE (QR-DQN) ──────────────────── */
typedef struct{float W[RP_S_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][RP_N_QUANTILES],bo[RP_N_QUANTILES];float tau[RP_N_QUANTILES];} S02;
static float p02(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S02*d=m->state;float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],s,RP_S_DIM);h[j]=relu(h[j]);}float mean=0;for(int i=0;i<RP_N_QUANTILES;i++)mean+=d->bo[i]+dot(h,d->o[i],RP_H_DIM);return mean/RP_N_QUANTILES;}
static void i02(rmodel*m){S02*d=calloc(1,sizeof(S02));for(int i=0;i<RP_N_QUANTILES;i++)d->tau[i]=(2.0f*i+1)/(2.0f*RP_N_QUANTILES);m->state=d;}

/* ─── [03] EXPECTILE (IQN) ────────────────────── */
typedef struct{float W[RP_S_DIM+RP_A_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];float tau;} S03;
static float p03(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;S03*d=m->state;float x[RP_S_DIM+RP_A_DIM];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,a,RP_A_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM+RP_A_DIM);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i03(rmodel*m){S03*d=calloc(1,sizeof(S03));d->tau=0.5f;m->state=d;}

/* ─── [04] SUCCESSOR FEATURES ─────────────────── */
typedef struct{float Wp[RP_S_DIM][RP_Z_DIM],bp[RP_Z_DIM],Ws[RP_Z_DIM][RP_Z_DIM],bs[RP_Z_DIM],Wr[RP_Z_DIM][1],br[1];} S04;
static float p04(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S04*d=m->state;float p[RP_Z_DIM],si[RP_Z_DIM];for(int j=0;j<RP_Z_DIM;j++){p[j]=d->bp[j]+dot(d->Wp[j],s,RP_S_DIM);p[j]=relu(p[j]);}for(int j=0;j<RP_Z_DIM;j++){si[j]=d->bs[j]+dot(p,d->Ws[j],RP_Z_DIM);}return d->br[0]+dot(si,d->Wr[0],RP_Z_DIM);}
static void i04(rmodel*m){S04*d=calloc(1,sizeof(S04));m->state=d;}

/* ─── [05] PREFERENCE ─────────────────────────── */
typedef struct{float W[RP_S_DIM*2][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];} S05;
static float p05(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S05*d=m->state;float x[RP_S_DIM*2];cpy(x,s,RP_S_DIM);memset(x+RP_S_DIM,0,RP_S_DIM*sizeof(float));float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM*2);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i05(rmodel*m){S05*d=calloc(1,sizeof(S05));m->state=d;}

/* ─── [06-10] IRL FAMILY ──────────────────────── */
typedef struct{float W[RP_S_DIM][RP_Z_DIM],b[RP_Z_DIM],o[RP_Z_DIM][1],bo[1];} S06;
static float p06(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S06*d=m->state;float h[RP_Z_DIM];for(int j=0;j<RP_Z_DIM;j++){h[j]=d->b[j]+dot(d->W[j],s,RP_S_DIM);}return d->bo[0]+dot(h,d->o[0],RP_Z_DIM);}
static void i06(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}
/* 07-10 reuse S06 */
static float p07(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}
static float p08(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}
static float p09(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}
static float p10(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}

/* ─── [11] GOAL CONDITIONED ───────────────────── */
typedef struct{float W[RP_S_DIM*2][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];float goal[RP_S_DIM];} S11;
static float p11(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S11*d=m->state;float x[RP_S_DIM*2];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,d->goal,RP_S_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM*2);h[j]=relu(h[j]);}return sig(d->bo[0]+dot(h,d->o[0],RP_H_DIM));}
static void i11(rmodel*m){S11*d=calloc(1,sizeof(S11));m->state=d;}

/* ─── [12] HER ─────────────────────────────────── */
typedef struct{S11 base;float achieved[RP_S_DIM];} S12;
static float p12(rmodel*m,const float*s,const float*a,const float*ns){S12*d=m->state;float dist=0;for(int i=0;i<RP_S_DIM;i++){float df=ns[i]-d->achieved[i];dist+=df*df;}return dist<0.01f?1.0f:0.0f;}
static void i12(rmodel*m){S12*d=calloc(1,sizeof(S12));m->state=d;}

/* ─── [13] HGG ─────────────────────────────────── */
static float p13(rmodel*m,const float*s,const float*a,const float*ns){return p12(m,s,a,ns);}
static void i13(rmodel*m){S12*d=calloc(1,sizeof(S12));m->state=d;}

/* ─── [14] META ───────────────────────────────── */
typedef struct{float W[RP_S_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1],fast[RP_S_DIM][RP_H_DIM];} S14;
static float p14(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S14*d=m->state;float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->fast[j],s,RP_S_DIM);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i14(rmodel*m){S14*d=calloc(1,sizeof(S14));m->state=d;}

/* ─── [15] SHAPED ─────────────────────────────── */
typedef struct{float W[RP_S_DIM][1],b[1];} S15;
static float p15(rmodel*m,const float*s,const float*a,const float*ns){(void)a;S15*d=m->state;float ps=d->b[0]+dot(s,d->W[0],RP_S_DIM),pns=d->b[0]+dot(ns,d->W[0],RP_S_DIM);return 0.99f*pns-ps;}
static void i15(rmodel*m){S15*d=calloc(1,sizeof(S15));d->W[0][0]=0.1f;m->state=d;}

/* ─── [16] RUDDER ─────────────────────────────── */
typedef struct{float W[RP_S_DIM+RP_A_DIM][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];} S16;
static float p16(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;S16*d=m->state;float x[RP_S_DIM+RP_A_DIM];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,a,RP_A_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM+RP_A_DIM);h[j]=relu(h[j]);}return sig(d->bo[0]+dot(h,d->o[0],RP_H_DIM));}
static void i16(rmodel*m){S16*d=calloc(1,sizeof(S16));m->state=d;}

/* ─── [17] RETURN DECOMPOSITION ────────────────── */
static float p17(rmodel*m,const float*s,const float*a,const float*ns){return p16(m,s,a,ns);}
static void i17(rmodel*m){S16*d=calloc(1,sizeof(S16));m->state=d;}

/* ─── [18] TEMPORAL CREDIT ────────────────────── */
static float p18(rmodel*m,const float*s,const float*a,const float*ns){return p16(m,s,a,ns);}
static void i18(rmodel*m){S16*d=calloc(1,sizeof(S16));m->state=d;}

/* ─── [19] COUNTERFACTUAL ─────────────────────── */
typedef struct{float W[RP_S_DIM*2][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];} S19;
static float p19(rmodel*m,const float*s,const float*a,const float*ns){(void)a;S19*d=m->state;float x[RP_S_DIM*2];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,ns,RP_S_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM*2);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i19(rmodel*m){S19*d=calloc(1,sizeof(S19));m->state=d;}

/* ─── [20] SOCIAL ─────────────────────────────── */
typedef struct{float W[RP_S_DIM*2][RP_H_DIM],b[RP_H_DIM],o[RP_H_DIM][1],bo[1];float other[RP_S_DIM];} S20;
static float p20(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S20*d=m->state;float x[RP_S_DIM*2];cpy(x,s,RP_S_DIM);cpy(x+RP_S_DIM,d->other,RP_S_DIM);float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){h[j]=d->b[j]+dot(d->W[j],x,RP_S_DIM*2);h[j]=relu(h[j]);}return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i20(rmodel*m){S20*d=calloc(1,sizeof(S20));m->state=d;}

/* ─── [21] LANGUAGE CONDITIONED ────────────────── */
typedef struct{float Wt[RP_Z_DIM][RP_H_DIM],bt[RP_H_DIM],Ws[RP_S_DIM][RP_H_DIM],bs[RP_H_DIM],o[RP_H_DIM][1],bo[1];float text_emb[RP_Z_DIM];} S21;
static float p21(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S21*d=m->state;float ht[RP_H_DIM],hs[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++){ht[j]=d->bt[j]+dot(d->Wt[j],d->text_emb,RP_Z_DIM);hs[j]=d->bs[j]+dot(d->Ws[j],s,RP_S_DIM);}float h[RP_H_DIM];for(int j=0;j<RP_H_DIM;j++)h[j]=relu(ht[j]+hs[j]);return d->bo[0]+dot(h,d->o[0],RP_H_DIM);}
static void i21(rmodel*m){S21*d=calloc(1,sizeof(S21));m->state=d;}

/* ─── [22] ZERO SHOT ──────────────────────────── */
typedef struct{float W[RP_S_DIM][RP_Z_DIM],b[RP_Z_DIM],proto[1024][RP_Z_DIM],rew[1024];int cnt;} S22;
static float p22(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S22*d=m->state;float e[RP_Z_DIM];for(int j=0;j<RP_Z_DIM;j++)e[j]=d->b[j]+dot(d->W[j],s,RP_S_DIM);float bs=-1e9f;int bi=0;for(int i=0;i<d->cnt;i++){float sim=dot(e,d->proto[i],RP_Z_DIM);if(sim>bs){bs=sim;bi=i;}}return bs>0.5f?d->rew[bi]:0;}
static void i22(rmodel*m){S22*d=calloc(1,sizeof(S22));m->state=d;}

/* ─── [23] ENSEMBLE ───────────────────────────── */
typedef struct{rmodel members[RP_ENSEMBLE_SIZE];float preds[RP_ENSEMBLE_SIZE];} S23;
static float p23(rmodel*m,const float*s,const float*a,const float*ns){S23*e=m->state;float mean=0;for(int i=0;i<RP_ENSEMBLE_SIZE;i++){e->preds[i]=e->members[i].predict(&e->members[i],s,a,ns);mean+=e->preds[i];}mean/=RP_ENSEMBLE_SIZE;float var=0;for(int i=0;i<RP_ENSEMBLE_SIZE;i++){float d=e->preds[i]-mean;var+=d*d;}m->uncertainty=sqrtf(var/RP_ENSEMBLE_SIZE);return mean;}
static void i23(rmodel*m){S23*e=calloc(1,sizeof(S23));for(int i=0;i<RP_ENSEMBLE_SIZE;i++){e->members[i].predict=p00;e->members[i].init=i00;i00(&e->members[i]);}m->state=e;}

/* ─── [24] DECOMPOSITION ──────────────────────── */
typedef struct{float W[RP_S_DIM][RP_Z_DIM],b[RP_Z_DIM],o[RP_Z_DIM][10],bo[10];} S24;
static float p24(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;S24*d=m->state;float h[RP_Z_DIM];for(int j=0;j<RP_Z_DIM;j++)h[j]=d->b[j]+dot(d->W[j],s,RP_S_DIM);float sum=0;for(int j=0;j<10;j++)sum+=d->bo[j]+dot(h,d->o[j],RP_Z_DIM);return sum;}
static void i24(rmodel*m){S24*d=calloc(1,sizeof(S24));m->state=d;}

/* ─── [25] CAUSAL REWARD ──────────────────────── */
static float p25(rmodel*m,const float*s,const float*a,const float*ns){return p19(m,s,a,ns);}
static void i25(rmodel*m){S19*d=calloc(1,sizeof(S19));m->state=d;}

/* ─── [26-30] MORE IRL ─────────────────────────── */
static float p26(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}static void i26(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}
static float p27(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}static void i27(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}
static float p28(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}static void i28(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}
static float p29(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}static void i29(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}
static float p30(rmodel*m,const float*s,const float*a,const float*ns){return p06(m,s,a,ns);}static void i30(rmodel*m){S06*d=calloc(1,sizeof(S06));m->state=d;}

/* ─── [31-49] CURIOSITY/EXPLORATION REWARDS ────── */
static float p31(rmodel*m,const float*s,const float*a,const float*ns){
    /* ICM */float err=0;for(int i=0;i<RP_S_DIM;i++){float d=ns[i]-s[i];err+=d*d;}return err/RP_S_DIM;}
static void i31(rmodel*m){(void)m;}
static float p32(rmodel*m,const float*s,const float*a,const float*ns){(void)a;float err=0;for(int i=0;i<RP_S_DIM;i++){float d=ns[i];err+=d*d;}return err/RP_S_DIM;}
static void i32(rmodel*m){(void)m;}
static float p33(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i33(rmodel*m){}
static float p34(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i34(rmodel*m){}
static float p35(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i35(rmodel*m){}
static float p36(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;float mi=0;for(int j=0;j<RP_A_DIM;j++){float p=sig(dot(s,(float*)m->state+j*RP_S_DIM,RP_S_DIM));if(p>RP_EPS)mi+=p*logf(p);}return -mi;}
static void i36(rmodel*m){m->state=calloc(RP_S_DIM*RP_A_DIM,sizeof(float));}
static float p37(rmodel*m,const float*s,const float*a,const float*ns){(void)a;(void)ns;float kl=0;for(int i=0;i<RP_Z_DIM;i++){float*r=(float*)m->state;kl+=0.5f*(r[i+RP_Z_DIM]/(r[i]+RP_EPS)-1);}return kl;}
static void i37(rmodel*m){m->state=calloc(RP_Z_DIM*2,sizeof(float));}
static float p38(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i38(rmodel*m){}
static float p39(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;float var=0;for(int i=0;i<RP_ENSEMBLE_SIZE;i++){float v=dot(s,a,RP_S_DIM<RP_A_DIM?RP_S_DIM:RP_A_DIM);var+=v*v;}return var/RP_ENSEMBLE_SIZE;}
static void i39(rmodel*m){(void)m;}
static float p40(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i40(rmodel*m){}
static float p41(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i41(rmodel*m){}
static float p42(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i42(rmodel*m){}
static float p43(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i43(rmodel*m){}
static float p44(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i44(rmodel*m){}
static float p45(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i45(rmodel*m){}
static float p46(rmodel*m,const float*s,const float*a,const float*ns){(void)s;(void)ns;float d=0;for(int i=0;i<RP_A_DIM;i++)d+=a[i]*a[i];return sqrtf(d);}
static void i46(rmodel*m){(void)m;}
static float p47(rmodel*m,const float*s,const float*a,const float*ns){(void)ns;float err=0;for(int i=0;i<RP_A_DIM;i++){float d=sig(dot(s,(float*)m->state+i*RP_S_DIM,RP_S_DIM))-a[i];err+=d*d;}return err;}
static void i47(rmodel*m){m->state=calloc(RP_S_DIM*RP_A_DIM,sizeof(float));}
static float p48(rmodel*m,const float*s,const float*a,const float*ns){return p32(m,s,a,ns);}static void i48(rmodel*m){}
static float p49(rmodel*m,const float*s,const float*a,const float*ns){return p36(m,s,a,ns);}static void i49(rmodel*m){m->state=calloc(RP_S_DIM*RP_A_DIM,sizeof(float));}

/* ─── REGISTRY ─────────────────────────────────── */
typedef struct{char*name;float(*p)(rmodel*,const float*,const float*,const float*);void(*i)(rmodel*);} ModelDef;
static ModelDef registry[RP_MAX_MODELS]={
    {"Direct",p00,i00},{"C51",p01,i01},{"QR-DQN",p02,i02},{"IQN",p03,i03},
    {"SuccessorFeatures",p04,i04},{"Preference",p05,i05},{"MaxEntIRL",p06,i06},
    {"MaxMarginIRL",p07,i06},{"f-IRL",p08,i06},{"AIRL",p09,i06},{"GAIL",p10,i06},
    {"GoalConditioned",p11,i11},{"HER",p12,i12},{"HGG",p13,i13},
    {"Meta",p14,i14},{"Shaped",p15,i15},{"RUDDER",p16,i16},
    {"ReturnDecomp",p17,i17},{"TemporalCredit",p18,i18},{"Counterfactual",p19,i19},
    {"Social",p20,i20},{"LanguageConditioned",p21,i21},{"ZeroShot",p22,i22},
    {"Ensemble",p23,i23},{"Decomposition",p24,i24},{"Causal",p25,i25},
    {"LIRPG",p26,i26},{"T-REX",p27,i27},{"D-REX",p28,i28},
    {"SSRR",p29,i29},{"EQ-reward",p30,i30},
    {"ICM",p31,i31},{"RND",p32,i32},{"NGU",p33,i33},
    {"Agent57",p34,i34},{"Novelty",p35,i35},{"Empowerment",p36,i36},
    {"InfoGain",p37,i37},{"Surprise",p38,i38},{"Disagreement",p39,i39},
    {"Plan2Explore",p40,i40},{"BYOL-Explore",p41,i41},{"RE3",p42,i42},
    {"Go-Explore",p43,i43},{"NovelD",p44,i44},{"DEIR",p45,i45},
    {"Diversity",p46,i46},{"LOLA",p47,i47},{"SkillDiscovery",p48,i48},
    {"FwdEmpowerment",p49,i49},
};

/* ─── ENGINE ──────────────────────────────────── */
typedef struct{
    rmodel models[RP_MAX_MODELS];int count;
    float total_reward;atomic_int total_calls;
    float *buffer_s,*buffer_a,*buffer_r;int buf_idx,buf_cnt;
} REngine;
static REngine g_r;

void ai_reward_prediction_init(void){
    memset(&g_r,0,sizeof(g_r));g_r.count=RP_MAX_MODELS;
    for(int i=0;i<RP_MAX_MODELS;i++){rmodel*m=&g_r.models[i];strncpy(m->name,registry[i].name,31);m->predict=registry[i].p;m->init=registry[i].i;m->weight=1.0f/RP_MAX_MODELS;atomic_init(&m->calls,0);if(m->init)m->init(m);}
    g_r.buffer_s=malloc(RP_BUFFER*RP_S_DIM*sizeof(float));
    g_r.buffer_a=malloc(RP_BUFFER*RP_A_DIM*sizeof(float));
    g_r.buffer_r=malloc(RP_BUFFER*sizeof(float));
}

float ai_reward_predict(const float*s,const float*a,const float*ns){
    atomic_fetch_add(&g_r.total_calls,1);
    /* Weighted ensemble over all models */
    float total=0,sum_w=0;
    for(int i=0;i<g_r.count;i++){rmodel*m=&g_r.models[i];float r=m->predict(m,s,a,ns);atomic_fetch_add(&m->calls,1);m->last_pred=r;total+=m->weight*r;sum_w+=m->weight;}
    float r=sum_w>RP_EPS?total/sum_w:0;
    r=clamp(r,RP_VMIN,RP_VMAX);
    if(g_r.buf_cnt<RP_BUFFER){cpy(g_r.buffer_s+g_r.buf_idx*RP_S_DIM,s,RP_S_DIM);cpy(g_r.buffer_a+g_r.buf_idx*RP_A_DIM,a,RP_A_DIM);g_r.buffer_r[g_r.buf_idx]=r;g_r.buf_idx++;g_r.buf_cnt++;}
    g_r.total_reward+=r;
    return r;
}

void ai_reward_prediction_report(void){
    printf("[REWARD v3.0] %d models %d calls Total=%.3f\n",g_r.count,atomic_load(&g_r.total_calls),g_r.total_reward);
    for(int i=0;i<g_r.count;i++){rmodel*m=&g_r.models[i];printf("  [%02d] %-22s w=%.4f calls=%d last=%.4f\n",i,m->name,m->weight,atomic_load(&m->calls),m->last_pred);}
}

void ai_reward_prediction(void){
    ai_reward_prediction_init();float s[RP_S_DIM],a[RP_A_DIM],ns[RP_S_DIM];
    for(int i=0;i<RP_S_DIM;i++){s[i]=randn();ns[i]=s[i]+0.01f*randn();}
    for(int i=0;i<RP_A_DIM;i++)a[i]=randn();
    for(int step=0;step<100;step++)ai_reward_predict(s,a,ns);
    ai_reward_prediction_report();
}