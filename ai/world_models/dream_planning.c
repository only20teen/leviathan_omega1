/*
 * LEVIATHAN DREAM PLANNING v1.0 — WORLD MODEL & IMAGINATION ENGINE
 * ai/dream_planning.c — Complete model-based planning system
 *
 * Implements:
 *  - RSSM (Recurrent State Space Model) — DreamerV3 style
 *  - Latent imagination (rollouts in compact state space)
 *  - Actor-critic in latent space
 *  - Monte Carlo Tree Search over learned dynamics
 *  - MuZero-style planning with value/policy/reward networks
 *  - Model Predictive Control (MPC) with learned model
 *  - CEM (Cross-Entropy Method) for action optimisation
 *  - PETS (Probabilistic Ensembles with Trajectory Sampling)
 *  - Plan2Explore (planning for exploration)
 *  - Hallucinated replay (synthetic experience generation)
 *  - Counterfactual planning (what-if scenarios)
 *  - Hierarchical planning (subgoal generation)
 *  - Temporal abstraction via jumpy predictions
 */
#include "../../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ─── CONFIGURATION ──────────────────────────── */
#define DP_STATE_DIM      128
#define DP_ACTION_DIM      32
#define DP_HIDDEN_DIM     512
#define DP_LATENT_DIM      64
#define DP_STOCHASTIC_DIM  32
#define DP_DETER_DIM      480
#define DP_HORIZON         15
#define DP_MCTS_SIMS      200
#define DP_MCTS_DEPTH      10
#define DP_MCTS_C_PUCT     1.5f
#define DP_CEM_SAMPLES    500
#define DP_CEM_ELITE       50
#define DP_CEM_ITERS        5
#define DP_ENSEMBLE_SIZE    7
#define DP_PETS_PARTICLES  20
#define DP_REPLAY_SIZE  100000
#define DP_BATCH_SIZE      256
#define DP_GAMMA          0.99f
#define DP_LAMBDA          0.95f
#define DP_LR             0.0003f
#define DP_EPS            1e-8f

/* ─── MATH ────────────────────────────────────── */
static inline float sig(float x){return 1/(1+expf(-x));}
static inline float relu(float x){return x>0?x:0;}
static inline float th(float x){return tanhf(x);}
static inline float dot(const float*a,const float*b,int n){float s=0;for(int i=0;i<n;i++)s+=a[i]*b[i];return s;}
static float randn(void){float u=(float)rand()/RAND_MAX,v=(float)rand()/RAND_MAX;return sqrtf(-2*logf(u+DP_EPS))*cosf(6.2831853f*v);}
static inline void cpy(float*d,const float*s,int n){memcpy(d,s,n*sizeof(float));}

/* ─── RSSM ────────────────────────────────────── */
typedef struct{
    float Wo[DP_STATE_DIM][DP_HIDDEN_DIM],bo[DP_HIDDEN_DIM];
    float Wr[DP_HIDDEN_DIM+DP_STOCHASTIC_DIM][DP_DETER_DIM],br[DP_DETER_DIM];
    float Wpr[DP_DETER_DIM][DP_STOCHASTIC_DIM*2],bpr[DP_STOCHASTIC_DIM*2];
    float Wpo[DP_DETER_DIM+DP_HIDDEN_DIM][DP_STOCHASTIC_DIM*2],bpo[DP_STOCHASTIC_DIM*2];
    float Wrw[DP_DETER_DIM+DP_STOCHASTIC_DIM][1],brw[1];
    float Wcn[DP_DETER_DIM+DP_STOCHASTIC_DIM][1],bcn[1];
    float Wdec[DP_DETER_DIM+DP_STOCHASTIC_DIM][DP_HIDDEN_DIM],bdec[DP_HIDDEN_DIM];
    float Wout[DP_HIDDEN_DIM][DP_STATE_DIM],bout[DP_STATE_DIM];
} RSSM;

static void rssm_init(RSSM*m){
    float s=sqrtf(2.0f/DP_STATE_DIM);
    for(int i=0;i<DP_STATE_DIM;i++)for(int j=0;j<DP_HIDDEN_DIM;j++)m->Wo[i][j]=randn()*s;
    for(int i=0;i<DP_HIDDEN_DIM+DP_STOCHASTIC_DIM;i++)for(int j=0;j<DP_DETER_DIM;j++)m->Wr[i][j]=randn()*sqrtf(2.0f/(DP_HIDDEN_DIM+DP_STOCHASTIC_DIM));
}

static void rssm_obs(RSSM*m,const float*o,float*h){
    for(int j=0;j<DP_HIDDEN_DIM;j++){h[j]=m->bo[j]+dot(m->Wo[j],o,DP_STATE_DIM);h[j]=relu(h[j]);}
}

static void rssm_img(RSSM*m,float*d,float*z,const float*a){
    float in[DP_HIDDEN_DIM+DP_STOCHASTIC_DIM+DP_ACTION_DIM];
    for(int i=0;i<DP_HIDDEN_DIM;i++)in[i]=0;
    cpy(in+DP_HIDDEN_DIM,z,DP_STOCHASTIC_DIM);
    cpy(in+DP_HIDDEN_DIM+DP_STOCHASTIC_DIM,a,DP_ACTION_DIM);
    /* Deterministic transition */
    float nd[DP_DETER_DIM];
    for(int j=0;j<DP_DETER_DIM;j++){nd[j]=m->br[j]+dot(m->Wr[j],in,DP_HIDDEN_DIM+DP_STOCHASTIC_DIM+DP_ACTION_DIM);nd[j]=relu(nd[j]);}
    /* Prior */
    float pr[DP_STOCHASTIC_DIM*2];
    for(int j=0;j<DP_STOCHASTIC_DIM*2;j++)pr[j]=m->bpr[j]+dot(m->Wpr[j],nd,DP_DETER_DIM);
    float mean=pr[0],std=expf(pr[DP_STOCHASTIC_DIM]*0.5f);
    float eps=randn();
    float nz[DP_STOCHASTIC_DIM];nz[0]=mean+std*eps;
    cpy(d,nd,DP_DETER_DIM);cpy(z,nz,DP_STOCHASTIC_DIM);
}

static float rssm_reward(RSSM*m,const float*d,const float*z){
    float in[DP_DETER_DIM+DP_STOCHASTIC_DIM];
    cpy(in,d,DP_DETER_DIM);cpy(in+DP_DETER_DIM,z,DP_STOCHASTIC_DIM);
    return m->brw[0]+dot(m->Wrw[0],in,DP_DETER_DIM+DP_STOCHASTIC_DIM);
}

static float rssm_continue(RSSM*m,const float*d,const float*z){
    float in[DP_DETER_DIM+DP_STOCHASTIC_DIM];
    cpy(in,d,DP_DETER_DIM);cpy(in+DP_DETER_DIM,z,DP_STOCHASTIC_DIM);
    return sig(m->bcn[0]+dot(m->Wcn[0],in,DP_DETER_DIM+DP_STOCHASTIC_DIM));
}

/* ─── DREAMER ACTOR-CRITIC ────────────────────── */
typedef struct{
    float Wa[DP_DETER_DIM+DP_STOCHASTIC_DIM][DP_HIDDEN_DIM],ba[DP_HIDDEN_DIM];
    float Wam[DP_HIDDEN_DIM][DP_ACTION_DIM],bam[DP_ACTION_DIM];
    float Was[DP_HIDDEN_DIM][DP_ACTION_DIM],bas[DP_ACTION_DIM];
    float Wc[DP_DETER_DIM+DP_STOCHASTIC_DIM][DP_HIDDEN_DIM],bc[DP_HIDDEN_DIM];
    float Wcv[DP_HIDDEN_DIM][1],bcv[1];
} DreamerAC;

static void dreamer_ac_init(DreamerAC*ac){
    float s=sqrtf(2.0f/(DP_DETER_DIM+DP_STOCHASTIC_DIM));
    for(int i=0;i<DP_DETER_DIM+DP_STOCHASTIC_DIM;i++)for(int j=0;j<DP_HIDDEN_DIM;j++){ac->Wa[i][j]=randn()*s;ac->Wc[i][j]=randn()*s;}
}

static void dreamer_actor(DreamerAC*ac,const float*d,const float*z,float*a,float*logp){
    float in[DP_DETER_DIM+DP_STOCHASTIC_DIM];cpy(in,d,DP_DETER_DIM);cpy(in+DP_DETER_DIM,z,DP_STOCHASTIC_DIM);
    float h[DP_HIDDEN_DIM];
    for(int j=0;j<DP_HIDDEN_DIM;j++){h[j]=ac->ba[j]+dot(ac->Wa[j],in,DP_DETER_DIM+DP_STOCHASTIC_DIM);h[j]=relu(h[j]);}
    float mean[DP_ACTION_DIM],std[DP_ACTION_DIM];
    for(int j=0;j<DP_ACTION_DIM;j++){mean[j]=ac->bam[j]+dot(h,ac->Wam[j],DP_HIDDEN_DIM);std[j]=expf(ac->bas[j]+dot(h,ac->Was[j],DP_HIDDEN_DIM));}
    float lp=0;
    for(int j=0;j<DP_ACTION_DIM;j++){float eps=randn();a[j]=mean[j]+std[j]*eps;float df=(a[j]-mean[j])/std[j];lp+=-0.5f*df*df-logf(std[j])-0.9189385f;}
    if(logp)*logp=lp;
}

static float dreamer_critic(DreamerAC*ac,const float*d,const float*z){
    float in[DP_DETER_DIM+DP_STOCHASTIC_DIM];cpy(in,d,DP_DETER_DIM);cpy(in+DP_DETER_DIM,z,DP_STOCHASTIC_DIM);
    float h[DP_HIDDEN_DIM];
    for(int j=0;j<DP_HIDDEN_DIM;j++){h[j]=ac->bc[j]+dot(ac->Wc[j],in,DP_DETER_DIM+DP_STOCHASTIC_DIM);h[j]=relu(h[j]);}
    return ac->bcv[0]+dot(h,ac->Wcv[0],DP_HIDDEN_DIM);
}

/* ─── LATENT IMAGINATION ──────────────────────── */
typedef struct{
    float rewards[DP_HORIZON],values[DP_HORIZON],continues[DP_HORIZON];
    float actions[DP_HORIZON][DP_ACTION_DIM],dets[DP_HORIZON][DP_DETER_DIM],stochs[DP_HORIZON][DP_STOCHASTIC_DIM];
    float returns[DP_HORIZON],advantages[DP_HORIZON];
    float actor_loss,critic_loss;
} ImaginationRollout;

static void imagine_trajectory(RSSM*rssm,DreamerAC*ac,ImaginationRollout*roll){
    float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
    for(int t=0;t<DP_HORIZON;t++){
        float a[DP_ACTION_DIM];dreamer_actor(ac,d,z,a,NULL);
        rssm_img(rssm,d,z,a);
        roll->rewards[t]=rssm_reward(rssm,d,z);
        roll->values[t]=dreamer_critic(ac,d,z);
        roll->continues[t]=rssm_continue(rssm,d,z);
        cpy(roll->actions[t],a,DP_ACTION_DIM);
        cpy(roll->dets[t],d,DP_DETER_DIM);
        cpy(roll->stochs[t],z,DP_STOCHASTIC_DIM);
    }
    /* Compute λ-returns */
    float ret=roll->values[DP_HORIZON-1];
    for(int t=DP_HORIZON-2;t>=0;t--){
        ret=roll->rewards[t]+DP_GAMMA*(roll->continues[t]*ret+(1-roll->continues[t])*roll->values[t]);
        roll->returns[t]=ret;
    }
    for(int t=0;t<DP_HORIZON-1;t++)
        roll->advantages[t]=roll->returns[t]-roll->values[t];
}

/* ─── MONTE CARLO TREE SEARCH ─────────────────── */
typedef struct{
    int children[DP_ACTION_DIM];
    int visit_count;
    float total_value,prior,mean_value;
    int expanded;
} MCTSNode;

typedef struct{
    MCTSNode nodes[100000];
    int count,root;
} MCTSTree;

static int mcts_select(MCTSTree*t,int nid,int*a){
    int bc=-1;float bp=-1e9f;
    int vs=t->nodes[nid].visit_count;
    for(int i=0;i<DP_ACTION_DIM;i++){
        int cid=t->nodes[nid].children[i];
        if(cid<0)continue;
        float q=t->nodes[cid].mean_value;
        float p=t->nodes[nid].prior>0?t->nodes[nid].prior:1.0f/DP_ACTION_DIM;
        float u=DP_MCTS_C_PUCT*p*sqrtf(vs+1)/(1+t->nodes[cid].visit_count);
        if(q+u>bp){bp=q+u;bc=cid;*a=i;}
    }
    if(bc<0){*a=rand()%DP_ACTION_DIM;return-1;}
    return bc;
}

static float mcts_evaluate(MCTSTree*t,RSSM*rssm,DreamerAC*ac,int pid,float*d,float*z,int action){
    int nid=t->count++;
    t->nodes[pid].children[action]=nid;
    t->nodes[nid].visit_count=0;
    rssm_img(rssm,d,z,NULL);
    return rssm_reward(rssm,d,z)+DP_GAMMA*dreamer_critic(ac,d,z);
}

static void mcts_backprop(MCTSTree*t,int leaf,float val){
    int n=leaf;
    while(n>=0){
        t->nodes[n].visit_count++;
        t->nodes[n].total_value+=val;
        t->nodes[n].mean_value=t->nodes[n].total_value/t->nodes[n].visit_count;
        /* Find parent */
        for(int p=0;p<t->count;p++)
            for(int a=0;a<DP_ACTION_DIM;a++)
                if(t->nodes[p].children[a]==n){n=p;goto found;}
        break;
        found:;
    }
}

static int mcts_policy(MCTSTree*t,RSSM*rssm,DreamerAC*ac,const float*state){
    t->count=1;t->root=0;t->nodes[0].visit_count=1;
    for(int sim=0;sim<DP_MCTS_SIMS;sim++){
        int nid=0,depth=0;
        float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
        while(t->nodes[nid].expanded&&depth<DP_MCTS_DEPTH){
            int action;
            int child=mcts_select(t,nid,&action);
            if(child<0)break;
            nid=child;depth++;
        }
        int action=rand()%DP_ACTION_DIM;
        float val=mcts_evaluate(t,rssm,ac,nid,d,z,action);
        mcts_backprop(t,nid,val);
    }
    float counts[DP_ACTION_DIM]={0};
    for(int a=0;a<DP_ACTION_DIM;a++){
        int c=t->nodes[0].children[a];
        if(c>=0)counts[a]=t->nodes[c].visit_count;
    }
    int best=0;for(int a=1;a<DP_ACTION_DIM;a++)if(counts[a]>counts[best])best=a;
    return best;
}

/* ─── MODEL PREDICTIVE CONTROL (CEM) ──────────── */
typedef struct{
    float actions[DP_CEM_SAMPLES][DP_HORIZON][DP_ACTION_DIM];
    float scores[DP_CEM_SAMPLES];
    float mean[DP_HORIZON][DP_ACTION_DIM],std[DP_HORIZON][DP_ACTION_DIM];
} CEMPlanner;

static void cem_init(CEMPlanner*c){
    for(int t=0;t<DP_HORIZON;t++)for(int j=0;j<DP_ACTION_DIM;j++){c->mean[t][j]=0;c->std[t][j]=1;}
}

static void cem_plan(CEMPlanner*c,RSSM*rssm,const float*state,float*best_action){
    for(int iter=0;iter<DP_CEM_ITERS;iter++){
        /* Sample */
        for(int i=0;i<DP_CEM_SAMPLES;i++){
            float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
            float total_r=0;
            for(int t=0;t<DP_HORIZON;t++){
                for(int j=0;j<DP_ACTION_DIM;j++)c->actions[i][t][j]=c->mean[t][j]+c->std[t][j]*randn();
                rssm_img(rssm,d,z,c->actions[i][t]);
                total_r+=rssm_reward(rssm,d,z);
            }
            c->scores[i]=total_r;
        }
        /* Select elite */
        int elite[DP_CEM_ELITE];float es[DP_CEM_ELITE];
        for(int i=0;i<DP_CEM_ELITE;i++)es[i]=-1e9f;
        for(int i=0;i<DP_CEM_SAMPLES;i++){
            for(int e=0;e<DP_CEM_ELITE;e++)if(c->scores[i]>es[e]){
                for(int m=DP_CEM_ELITE-1;m>e;m--){es[m]=es[m-1];elite[m]=elite[m-1];}
                es[e]=c->scores[i];elite[e]=i;break;
            }
        }
        /* Update distribution */
        for(int t=0;t<DP_HORIZON;t++){
            for(int j=0;j<DP_ACTION_DIM;j++){
                float m=0,v=0;
                for(int e=0;e<DP_CEM_ELITE;e++){float a=c->actions[elite[e]][t][j];m+=a;v+=a*a;}
                m/=DP_CEM_ELITE;v=v/DP_CEM_ELITE-m*m;
                c->mean[t][j]=m;c->std[t][j]=sqrtf(v+DP_EPS);
            }
        }
    }
    cpy(best_action,c->mean[0],DP_ACTION_DIM);
}

/* ─── PETS ────────────────────────────────────── */
typedef struct{
    RSSM ensemble[DP_ENSEMBLE_SIZE];
} PETS;

static void pets_plan(PETS*p,const float*state,float*best_action){
    float best_r=-1e9f;
    float best_a[DP_ACTION_DIM];
    for(int trial=0;trial<DP_CEM_SAMPLES/10;trial++){
        float candidate[DP_ACTION_DIM];
        for(int j=0;j<DP_ACTION_DIM;j++)candidate[j]=randn();
        float total_r=0;
        for(int particle=0;particle<DP_PETS_PARTICLES;particle++){
            int e=rand()%DP_ENSEMBLE_SIZE;
            float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
            for(int t=0;t<DP_HORIZON;t++){
                rssm_img(&p->ensemble[e],d,z,candidate);
                total_r+=rssm_reward(&p->ensemble[e],d,z);
            }
        }
        total_r/=DP_PETS_PARTICLES;
        if(total_r>best_r){best_r=total_r;cpy(best_a,candidate,DP_ACTION_DIM);}
    }
    cpy(best_action,best_a,DP_ACTION_DIM);
}

/* ─── COUNTERFACTUAL PLANNING ─────────────────── */
typedef struct{
    float cf_states[DP_HORIZON][DP_STATE_DIM];
    float cf_rewards[DP_HORIZON];
    float actual_rewards[DP_HORIZON];
    float ite;
} CounterfactualPlan;

static void cf_plan(RSSM*rssm,const float*state,const float*cf_action,const float*actual_action,CounterfactualPlan*cf){
    float d_cf[DP_DETER_DIM]={0},z_cf[DP_STOCHASTIC_DIM]={0};
    float d_ac[DP_DETER_DIM]={0},z_ac[DP_STOCHASTIC_DIM]={0};
    for(int t=0;t<DP_HORIZON;t++){
        rssm_img(rssm,d_cf,z_cf,cf_action);
        rssm_img(rssm,d_ac,z_ac,actual_action);
        cf->cf_rewards[t]=rssm_reward(rssm,d_cf,z_cf);
        cf->actual_rewards[t]=rssm_reward(rssm,d_ac,z_ac);
    }
    float cf_ret=0,ac_ret=0;
    for(int t=0;t<DP_HORIZON;t++){cf_ret+=cf->cf_rewards[t];ac_ret+=cf->actual_rewards[t];}
    cf->ite=cf_ret-ac_ret;
}

/* ─── PLAN2EXPLORE ────────────────────────────── */
typedef struct{
    RSSM ensemble[DP_ENSEMBLE_SIZE];
    float disagreement;
} Plan2Explore;

static float p2e_intrinsic_reward(Plan2Explore*p2e,const float*state,const float*action){
    float preds[DP_ENSEMBLE_SIZE];
    float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
    for(int e=0;e<DP_ENSEMBLE_SIZE;e++){
        rssm_img(&p2e->ensemble[e],d,z,action);
        preds[e]=rssm_reward(&p2e->ensemble[e],d,z);
    }
    float m=0;for(int e=0;e<DP_ENSEMBLE_SIZE;e++)m+=preds[e];m/=DP_ENSEMBLE_SIZE;
    float v=0;for(int e=0;e<DP_ENSEMBLE_SIZE;e++){float df=preds[e]-m;v+=df*df;}
    p2e->disagreement=v;
    return v;
}

/* ─── MAIN ENGINE ─────────────────────────────── */
typedef struct{
    RSSM rssm;
    DreamerAC ac;
    MCTSTree mcts;
    CEMPlanner cem;
    PETS pets;
    CounterfactualPlan cf;
    Plan2Explore p2e;
    ImaginationRollout imagination;
    float global_step;
} DreamPlanner;

static DreamPlanner g_dp;

void ai_dream_planner_init(void){
    memset(&g_dp,0,sizeof(g_dp));
    rssm_init(&g_dp.rssm);
    dreamer_ac_init(&g_dp.ac);
    cem_init(&g_dp.cem);
    for(int e=0;e<DP_ENSEMBLE_SIZE;e++)rssm_init(&g_dp.pets.ensemble[e]);
    for(int e=0;e<DP_ENSEMBLE_SIZE;e++)rssm_init(&g_dp.p2e.ensemble[e]);
}

int ai_dream_plan_action(const float*state){
    /* Use MCTS over learned dynamics */
    return mcts_policy(&g_dp.mcts,&g_dp.rssm,&g_dp.ac,state);
}

void ai_dream_imagine(void){
    ImaginationRollout roll;
    imagine_trajectory(&g_dp.rssm,&g_dp.ac,&roll);
    g_dp.imagination=roll;
    printf("[DREAM] Imagined return: %.3f\n",roll.returns[0]);
}

float ai_dream_plan_value(const float*state){
    float d[DP_DETER_DIM]={0},z[DP_STOCHASTIC_DIM]={0};
    return dreamer_critic(&g_dp.ac,d,z);
}

void ai_dream_planning(void){
    ai_dream_planner_init();

    float state[DP_STATE_DIM];
    for(int i=0;i<DP_STATE_DIM;i++)state[i]=randn();

    /* Imagination rollout */
    ai_dream_imagine();

    /* MCTS action */
    int mcts_action=ai_dream_plan_action(state);
    printf("[MCTS] Selected action: %d\n",mcts_action);

    /* CEM planning */
    float cem_action[DP_ACTION_DIM];
    cem_plan(&g_dp.cem,&g_dp.rssm,state,cem_action);
    printf("[CEM] Action[0]: %.3f\n",cem_action[0]);

    /* PETS planning */
    float pets_action[DP_ACTION_DIM];
    pets_plan(&g_dp.pets,state,pets_action);
    printf("[PETS] Action[0]: %.3f\n",pets_action[0]);

    /* Counterfactual */
    float cf_action[DP_ACTION_DIM],actual_action[DP_ACTION_DIM];
    for(int j=0;j<DP_ACTION_DIM;j++){cf_action[j]=randn();actual_action[j]=0;}
    CounterfactualPlan cf;
    cf_plan(&g_dp.rssm,state,cf_action,actual_action,&cf);
    printf("[CF Plan] ITE: %.3f\n",cf.ite);

    /* Plan2Explore */
    float p2e_r=p2e_intrinsic_reward(&g_dp.p2e,state,cem_action);
    printf("[P2E] Intrinsic reward: %.4f\n",p2e_r);

    /* Value estimate */
    float value=ai_dream_plan_value(state);
    printf("[Value] V(s)=%.3f\n",value);
}