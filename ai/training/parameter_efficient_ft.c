/*
 * LEVIATHAN ULTRA NEXUS v1.0
 * Единый модуль STYX: распределённый оптимизатор ZeRO + квантовая пена.
 * Компиляция: gcc -O3 -march=native -o leviathan leviathan.c -lm -lpthread
 */
#include "../../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <complex.h>

/* ─── ZeRO ──────────────────────────────────────── */
#define ZN (256*1024*1024)
#define ZW 64

typedef struct {
    float *p, *g; int N, rank, W;
    int *hist, hptr, hlen, *acnt;
    float *res, *m, *v, th, *cbuf; int cmax;
    float lr, b1, b2, clip;
    int *ver, *own, *use, *dead; int dcnt, *last_hb;
    float sa; int step;
} ZeRO;

static ZeRO z;

static inline float rf(void) { return (float)rand()/RAND_MAX - 0.5f; }

static void z_init(int N, int rank, int W) {
    z.N=N; z.rank=rank; z.W=W;
    z.p=calloc(N,4); z.g=calloc(N,4);
    z.hist=calloc(256,4); z.hlen=256; z.acnt=calloc(N,4);
    z.res=calloc(N,4); z.m=calloc(N,4); z.v=calloc(N,4);
    z.th=0.0005f; z.cmax=N/10; z.cbuf=malloc(z.cmax*4);
    z.ver=calloc(N,4); z.own=malloc(N*4); z.use=calloc(N,4);
    z.dead=calloc(W,4); z.last_hb=calloc(W,4);
    z.lr=0.001f; z.b1=0.9f; z.b2=0.999f; z.clip=1.0f;
}

static void z_prec(int pid) { z.hist[z.hptr]=pid; z.hptr=(z.hptr+1)%z.hlen; z.acnt[pid]++; }
static int* z_pref(int *cnt) {
    if(z.hptr<3){*cnt=0;return NULL;}
    int p0=z.hist[(z.hptr-3+z.hlen)%z.hlen],p1=z.hist[(z.hptr-2+z.hlen)%z.hlen],p2=z.hist[(z.hptr-1+z.hlen)%z.hlen];
    int *sc=calloc(z.N,sizeof(int));
    for(int i=0;i<z.hlen-3;i++){int a=z.hist[i],b=z.hist[i+1],c=z.hist[i+2];if(a==p0&&b==p1&&c==p2)sc[z.hist[i+3]]++;}
    int *pr=malloc(ZW*sizeof(int)); *cnt=0;
    for(int j=0;j<ZW&&j<z.N;j++){int best=-1,bs=0;for(int p=0;p<z.N;p++)if(sc[p]>bs){bs=sc[p];best=p;}if(best>=0&&bs>0){pr[(*cnt)++]=best;sc[best]=0;}}
    free(sc); return pr;
}

static int z_compress(float *g, float *idx) {
    int snt=0;
    for(int i=0;i<z.N;i++){
        z.res[i]+=g[i]; z.m[i]=z.m[i]*0.9f+z.res[i]*0.1f;
        float v=z.m[i];
        if(fabsf(v)>z.th&&snt<z.cmax){z.cbuf[snt]=v;idx[snt]=(float)i;snt++;z.m[i]=0;z.res[i]=0;}
    }
    if(snt<z.N*0.0005f*0.5f)z.th*=0.9f;else if(snt>z.N*0.0005f*2.0f)z.th*=1.1f;
    return snt;
}

static float z_stale(int pid, float g) { int vd=z.ver[pid]; z.sa=z.sa*0.99f+vd*0.01f; return g*expf(-0.1f*vd); }
static int z_migrate(int pid) { float rate=(float)z.use[pid]/(z.step+1); if(rate>100&&z.own[pid]!=z.rank)return 1; if(rate<10&&z.own[pid]==z.rank)return 2; return 0; }
static void z_allred(float *d, int n) { int alive=z.W-z.dcnt; if(alive>0)for(int i=0;i<n;i++)d[i]/=alive; }
static void z_fail(int rank) {
    for(int i=0;i<z.dcnt;i++)if(z.dead[i]==rank)return;
    z.dead[z.dcnt++]=rank;
    for(int i=0;i<z.N;i++){if(z.own[i]==rank){int t=(rank+1+i)%z.W;while(1){int dead=0;for(int j=0;j<z.dcnt;j++)if(z.dead[j]==t){dead=1;break;}if(!dead)break;t=(t+1)%z.W;}z.own[i]=t;}}
}

static void z_step(void) {
    if(!z.p) return;
    for(int i=0;i<z.N;i++)z.g[i]=rf()*0.001f;
    float gn=0;for(int i=0;i<z.N;i++)gn+=z.g[i]*z.g[i];gn=sqrtf(gn);
    if(gn>z.clip){float s=z.clip/gn;for(int i=0;i<z.N;i++)z.g[i]*=s;}
    if(gn>z.clip)z.clip*=1.01f;else z.clip*=0.999f;

    float *idx=malloc(z.N*sizeof(float));
    int cnt=z_compress(z.g,idx);
    z_allred(z.cbuf,cnt);

    for(int i=0;i<cnt;i++){
        int pid=(int)idx[i]; float g=z_stale(pid,z.cbuf[i]);
        z.m[pid]=z.m[pid]*z.b1+g*(1-z.b1); z.v[pid]=z.v[pid]*z.b2+g*g*(1-z.b2);
        z.p[pid]-=z.lr*z.m[pid]/(sqrtf(z.v[pid])+1e-7f);
        z.ver[pid]++; z_prec(pid); z.use[pid]++;
    }

    int pc; int *pr=z_pref(&pc);
    if(pr){for(int i=0;i<pc;i++){if(z.own[pr[i]]!=z.rank){/*запрос*/}} free(pr);}

    for(int i=0;i<cnt;i++){int pid=(int)idx[i];int act=z_migrate(pid);if(act==1)z.own[pid]=z.rank;else if(act==2)z.own[pid]=(z.rank+1)%z.W;}

    for(int i=0;i<z.W;i++){if(z.last_hb[i]+100<z.step&&i!=z.rank)z_fail(i);}
    z.last_hb[z.rank]=z.step;
    free(idx); z.step++;
}

/* ─── Quantum Foam ─────────────────────────────── */
#define QP 16
#define QT (QP*QP*QP)
#define QW 64
#define QF 6

typedef struct {
    complex float amp; float curv;
    int worms[QW]; float wght[QW]; int wcnt;
} QCell;

typedef struct {
    QCell cells[QT];
    complex float screen[QF][QP*QP];
    float lambda, weights[8]; int active; uint64_t age; int step;
} QFoam;

static QFoam q;

static inline int qi(int x,int y,int z){return(z*QP+y)*QP+x;}

static void q_init(void) {
    for(int i=0;i<QT;i++){
        float theta=rf()*2*M_PI,phi=rf()*M_PI;
        q.cells[i].amp=cosf(theta/2)+sinf(theta/2)*(cosf(phi)+I*sinf(phi));
        float n=cabsf(q.cells[i].amp);if(n>1e-7f)q.cells[i].amp/=n;
    }
    q.lambda=0.001f; for(int u=0;u<8;u++)q.weights[u]=1.0f/8;
}

static void q_gate(QCell *c, int t) {
    complex float a=c->amp,b=c->amp*I;
    switch(t){case 1:c->amp=(a+b)/sqrtf(2);break;case 2:c->amp=b;break;case 3:c->amp=-a;break;}
}
static void q_entangle(QCell *c1, QCell *c2) {
    float p=cabsf(c1->amp)*cabsf(c1->amp);
    if(rf()<p){complex float t=c2->amp;c2->amp=c1->amp;c1->amp=t;}
}
static void q_wormhole(QCell *a, QCell *b, float w) {
    if(a->wcnt<QW&&b->wcnt<QW){int ia=a-q.cells,ib=b-q.cells;a->worms[a->wcnt]=ib;a->wght[a->wcnt]=w;a->wcnt++;b->worms[b->wcnt]=ia;b->wght[b->wcnt]=w;b->wcnt++;}
}
static void q_gravity(void) {
    for(int i=0;i<QT;i++){
        QCell *c=&q.cells[i]; float pot=0;
        int x=i%QP,y=(i/QP)%QP,z=i/(QP*QP);
        int n[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(int k=0;k<6;k++){int nx=(x+n[k][0]+QP)%QP,ny=(y+n[k][1]+QP)%QP,nz=(z+n[k][2]+QP)%QP;pot+=q.cells[qi(nx,ny,nz)].curv;}
        for(int w=0;w<c->wcnt;w++)pot+=q.cells[c->worms[w]].curv*c->wght[w];
        c->curv=0.9f*c->curv+0.1f*pot;
    }
}
static void q_screen(void) {
    for(int f=0;f<QF;f++){complex float *s=q.screen[f];for(int i=0;i<QP;i++)for(int j=0;j<QP;j++){int cell;if(f==0)cell=qi(i,j,0);else if(f==1)cell=qi(i,j,QP-1);else if(f==2)cell=qi(0,i,j);else if(f==3)cell=qi(QP-1,i,j);else if(f==4)cell=qi(i,0,j);else cell=qi(i,QP-1,j);s[i*QP+j]=q.cells[cell].amp;}}
}
static void q_decohere(void) {
    float r=rf()+0.5f,cum=0;for(int u=0;u<8;u++){cum+=q.weights[u];if(r<=cum){q.active=u;break;}}
    q.weights[q.active]*=1.1f;float s=0;for(int u=0;u<8;u++)s+=q.weights[u];for(int u=0;u<8;u++)q.weights[u]/=s;
}
static void q_learn(QCell *c, float *data, int n) {
    float base=0;for(int i=0;i<n;i++)base+=data[i]*cabsf(c->amp);
    float pert=0.001f;complex float orig=c->amp;
    c->amp+=pert*(rf()+I*rf());float newv=0;for(int i=0;i<n;i++)newv+=data[i]*cabsf(c->amp);
    float grad=(newv-base)/pert;c->amp=orig+0.01f*grad;
}
static void q_step(void) {
    for(int i=0;i<QT;i++){q_gate(&q.cells[i],rand()%4);if(i%10==0){int j=rand()%QT;if(i!=j)q_entangle(&q.cells[i],&q.cells[j]);}}
    q_gravity();
    for(int i=0;i<QT;i++)for(int j=i+1;j<QT;j++){float ov=cabsf(q.cells[i].amp+q.cells[j].amp);if(ov>0.9f)q_wormhole(&q.cells[i],&q.cells[j],ov);}
    q_screen(); q_decohere(); q.age++;
}

/* ─── Единый tick ──────────────────────────────── */
static int nexus_tick(mod *m) {
    if(z.step==0){z_init(10000000,0,8);q_init();}
    z_step(); q_step();
    if(z.step%10==0){float d[4]={rf(),rf(),rf(),rf()};q_learn(&q.cells[rand()%QT],d,4);}
    return 0;
}

void nexus_init(void) {
    extern int styx_register_module(const char*,...);
    styx_register_module("UltraNexus", NULL, nexus_tick, NULL, NULL);
}