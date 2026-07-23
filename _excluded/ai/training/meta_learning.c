/*
 * LEVIATHAN v18.0 — ABSOLUTE CONVERGENCE
 * Все улучшения v14–v17 в компактном стиле v13.1.
 * gcc -O3 -march=native -o leviathan leviathan.c -lm -lpthread
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <dlfcn.h>
#include <complex.h>
#include <stdint.h>

/* PAL */
typedef struct{void*(*a)(size_t);void(*f)(void*);int(*rd)(const char*,uint8_t**,size_t*);int(*wr)(const char*,const uint8_t*,size_t);int(*dl)(const char*);int(*run)(const char*);void(*s)(int);uint64_t(*t)(void);void*(*o)(const char*);void*(*y)(void*,const char*);int(*c)(void*);char os[32];int root;}pal;
void*l_a(size_t s){return malloc(s);}void l_f(void*p){free(p);}
int l_rd(const char*n,uint8_t**d,size_t*z){FILE*f=fopen(n,"rb");if(!f)return-1;fseek(f,0,2);*z=ftell(f);rewind(f);*d=malloc(*z+1);fread(*d,1,*z,f);fclose(f);(*d)[*z]=0;return 0;}
int l_wr(const char*n,const uint8_t*d,size_t z){FILE*f=fopen(n,"wb");if(!f)return-1;fwrite(d,1,z,f);fclose(f);return 0;}
int l_dl(const char*n){return unlink(n);}int l_run(const char*c){return system(c);}
void l_s(int m){usleep(m*1000);}
uint64_t l_t(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec*1000+ts.tv_nsec/1000000;}
void*l_o(const char*n){return dlopen(n,RTLD_NOW);}void*l_y(void*h,const char*s){return dlsym(h,s);}int l_c(void*h){return dlclose(h);}
int l_root(void){return geteuid()==0;}
pal*pa_new(void){pal*p=calloc(1,sizeof(pal));p->a=l_a;p->f=l_f;p->rd=l_rd;p->wr=l_wr;p->dl=l_dl;p->run=l_run;p->s=l_s;p->t=l_t;p->o=l_o;p->y=l_y;p->c=l_c;p->root=l_root();return p;}

/* POOL */
#define POOL_SZ (64*1024*1024)
static char pool[POOL_SZ];static size_t pu=0;
static void* pa(size_t sz){if(pu+sz>POOL_SZ)return NULL;void* r=pool+pu;pu+=sz;return r;}

/* KERNEL */
#define NM 64
#define EQ 1024
typedef enum{P_LOW=0,P_NORM,P_HIGH,P_CRIT}prio_t;
typedef struct{uint32_t ty;uint64_t ts,pl[4],src,dst;prio_t prio;}ev;
typedef struct mod{int id;char n[32];int(*init)(struct mod*);int(*tick)(struct mod*);int(*onev)(struct mod*,ev*);void(*shut)(struct mod*);void*st;int ac;uint64_t ltu,ttu,tc;}mod;
typedef struct{pal*p;mod ms[NM];int mc;ev*q;int hd,tl;pthread_t et;int rn;uint64_t bt;}krn;
static krn k;
static void ev_emit(uint32_t ty,uint32_t src,uint32_t dst,uint64_t*pl,prio_t pr){int i=k.hd%EQ;ev*e=&k.q[i];k.hd++;e->ty=ty;e->ts=k.p->t();e->src=src;e->dst=dst;if(pl)memcpy(e->pl,pl,32);e->prio=pr;}
static int ev_cmp(const void*a,const void*b){return((ev*)b)->prio-((ev*)a)->prio;}
static void*ev_loop(void*a){while(k.rn){while(k.tl!=k.hd){int n=k.hd-k.tl;if(n>EQ)n=EQ;ev*b=&k.q[k.tl%EQ];qsort(b,n,sizeof(ev),ev_cmp);for(int i=0;i<n;i++){ev*e=&b[i];if(e->dst==0xFFFFFFFF)for(int j=0;j<k.mc;j++)if(k.ms[j].ac&&k.ms[j].onev)k.ms[j].onev(&k.ms[j],e);else if(e->dst<k.mc&&k.ms[e->dst].ac&&k.ms[e->dst].onev)k.ms[e->dst].onev(&k.ms[e->dst],e);}k.tl+=n;}k.p->s(1);}return 0;}
int k_reg(const char*n,int(*init)(mod*),int(*tick)(mod*),int(*onev)(mod*,ev*),void(*shut)(mod*)){if(k.mc>=NM)return-1;mod*m=&k.ms[k.mc];m->id=k.mc++;strncpy(m->n,n,31);m->init=init;m->tick=tick;m->onev=onev;m->shut=shut;m->ac=1;if(init)init(m);return m->id;}
void k_init(pal*p){memset(&k,0,sizeof(k));k.p=p;k.q=pa(EQ*sizeof(ev));k.rn=1;k.bt=p->t();pthread_create(&k.et,0,ev_loop,0);}
void k_tick(void){for(int i=0;i<k.mc;i++)if(k.ms[i].ac&&k.ms[i].tick){uint64_t s=k.p->t();k.ms[i].tick(&k.ms[i]);uint64_t e=k.p->t()-s;k.ms[i].ltu=e;k.ms[i].ttu+=e;k.ms[i].tc++;}}

/* MIXED PRECISION */
typedef uint16_t f16;
static f16 f2f16(float v){uint32_t b=*(uint32_t*)&v,s=b>>31,e=(b>>23)&0xFF,m=b&0x7FFFFF;if(e==0xFF)return(s<<15)|(0x1F<<10)|(m>>13);if(e==0)return s<<15;int e16=(int)e-127+15;if(e16>=0x1F)return(s<<15)|(0x1F<<10);if(e16<=0)return s<<15;return(s<<15)|(e16<<10)|(m>>13);}
static float f162f(f16 v){uint32_t s=v>>15,e=(v>>10)&0x1F,m=v&0x3FF;if(e==0x1F){uint32_t b=(s<<31)|(0xFF<<23)|(m<<13);return*(float*)&b;}if(e==0){if(!m){uint32_t b=s<<31;return*(float*)&b;}e=1;while(!(m&0x400)){m<<=1;e--;}m&=0x3FF;}uint32_t e32=e-15+127,b=(s<<31)|(e32<<23)|(m<<13);return*(float*)&b;}
typedef struct{f16*w1,*w2,*b1,*b2;float*w1m,*w2m,*b1m,*b2m,*g1,*g2,*gb1,*gb2,sc;int st;}MP;static MP mp;
static int mpi(mod*m){int in=64,hid=128,out=64;mp.w1=pa(in*hid*2);mp.w2=pa(hid*out*2);mp.b1=pa(hid*2);mp.b2=pa(out*2);mp.w1m=pa(in*hid*4);mp.w2m=pa(hid*out*4);mp.b1m=pa(hid*4);mp.b2m=pa(out*4);mp.g1=pa(in*hid*4);mp.g2=pa(hid*out*4);mp.gb1=pa(hid*4);mp.gb2=pa(out*4);mp.sc=1024;for(int i=0;i<in*hid;i++){mp.w1m[i]=((float)rand()/RAND_MAX-.5f)*.1f;mp.w1[i]=f2f16(mp.w1m[i]);}for(int i=0;i<hid*out;i++){mp.w2m[i]=((float)rand()/RAND_MAX-.5f)*.1f;mp.w2[i]=f2f16(mp.w2m[i]);}return 0;}
static int mpt(mod*m){float in[64],tg[64];for(int i=0;i<64;i++){in[i]=(float)rand()/RAND_MAX;tg[i]=(float)rand()/RAND_MAX;}f16 hf[128],of[64];for(int h=0;h<128;h++){float s=f162f(mp.b1[h]);for(int i=0;i<64;i++)s+=f162f(mp.w1[i*128+h])*in[i];hf[h]=f2f16(s>0?s:0);}for(int o=0;o<64;o++){float s=f162f(mp.b2[o]);for(int h=0;h<128;h++)s+=f162f(mp.w2[h*64+o])*f162f(hf[h]);of[o]=f2f16(s);}memset(mp.g1,0,64*128*4);memset(mp.g2,0,128*64*4);memset(mp.gb1,0,128*4);memset(mp.gb2,0,64*4);float go[64],sc=mp.sc;for(int o=0;o<64;o++)go[o]=2*(f162f(of[o])-tg[o])*sc;for(int h=0;h<128;h++){float hv=f162f(hf[h]);if(hv>0)for(int o=0;o<64;o++)mp.g2[h*64+o]+=hv*go[o];}for(int h=0;h<128;h++){float gh=0;for(int o=0;o<64;o++)gh+=f162f(mp.w2[h*64+o])*go[o];if(f162f(hf[h])<=0)gh=0;mp.gb1[h]+=gh;for(int i=0;i<64;i++)mp.g1[i*128+h]+=in[i]*gh;}for(int o=0;o<64;o++)mp.gb2[o]+=go[o];float inv=1/sc;for(int i=0;i<64*128;i++)mp.g1[i]*=inv;for(int i=0;i<128*64;i++)mp.g2[i]*=inv;for(int h=0;h<128;h++)mp.gb1[h]*=inv;for(int o=0;o<64;o++)mp.gb2[o]*=inv;float cp=10,lr=.001f;for(int i=0;i<64*128;i++){if(mp.g1[i]>cp)mp.g1[i]=cp;if(mp.g1[i]<-cp)mp.g1[i]=-cp;mp.w1m[i]-=lr*mp.g1[i];mp.w1[i]=f2f16(mp.w1m[i]);}for(int i=0;i<128*64;i++){if(mp.g2[i]>cp)mp.g2[i]=cp;if(mp.g2[i]<-cp)mp.g2[i]=-cp;mp.w2m[i]-=lr*mp.g2[i];mp.w2[i]=f2f16(mp.w2m[i]);}int ov=0;for(int i=0;i<64*128;i++)if(isinf(mp.g1[i])||isnan(mp.g1[i]))ov=1;if(ov){mp.sc/=2;if(mp.sc<1)mp.sc=1;mp.st=0;}else{mp.st++;if(mp.st>100){mp.sc*=2;if(mp.sc>65536)mp.sc=65536;mp.st=0;}}return 0;}

/* PLASMA MHD */
#define GS 64
#define CC (GS*GS)
#define DT 0.01f
typedef struct{float r,vx,vy,T,p,w,E,q,B;}cl;
typedef struct{cl c[CC];uint64_t st;}fld;
static fld g;
static inline int ci(int x,int y){return(y%GS)*GS+(x%GS);}
static void inject(float s){int x=rand()%GS,y=rand()%GS;for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int i=ci(x+dx,y+dy);float d=sqrtf(dx*dx+dy*dy)+.1f,f=expf(-d*d)*s;g.c[i].r+=f;g.c[i].vx+=dx/(d+.1f)*f*.1f;g.c[i].vy+=dy/(d+.1f)*f*.1f;g.c[i].T+=f*.5f;g.c[i].q+=f*.2f;}}
static void step(void){cl n[CC];float d=DT;for(int i=0;i<CC;i++){int x=i%GS,y=i/GS;cl*c=&g.c[i],*o=&n[i];int sx=(int)(x-c->vx*d+GS)%GS,sy=(int)(y-c->vy*d+GS)%GS;cl*s=&g.c[ci(sx,sy)];o->r=s->r;o->vx=s->vx;o->vy=s->vy;o->T=s->T;o->q=s->q;o->B=s->B;float lvx=0,lvy=0,lr=0,lB=0;lvx+=g.c[ci(x+1,y)].vx+g.c[ci(x-1,y)].vx+g.c[ci(x,y+1)].vx+g.c[ci(x,y-1)].vx-4*c->vx;lvy+=g.c[ci(x+1,y)].vy+g.c[ci(x-1,y)].vy+g.c[ci(x,y+1)].vy+g.c[ci(x,y-1)].vy-4*c->vy;lr+=g.c[ci(x+1,y)].r+g.c[ci(x-1,y)].r+g.c[ci(x,y+1)].r+g.c[ci(x,y-1)].r-4*c->r;lB+=g.c[ci(x+1,y)].B+g.c[ci(x-1,y)].B+g.c[ci(x,y+1)].B+g.c[ci(x,y-1)].B-4*c->B;o->vx+=.1f*lvx*d;o->vy+=.1f*lvy*d;o->r+=.01f*lr*d;o->B+=.05f*lB*d;float Ex=(g.c[ci(x+1,y)].q-g.c[ci(x-1,y)].q)*.5f,Ey=(g.c[ci(x,y+1)].q-g.c[ci(x,y-1)].q)*.5f;o->vx+=o->q*(Ex+o->vy*o->B)*d*.01f;o->vy+=o->q*(Ey-o->vx*o->B)*d*.01f;o->p=.5f*o->r*o->r;o->w=(o->vx*o->vx+o->vy*o->vy)*.5f+o->p*o->r;}memcpy(g.c,n,sizeof(n));g.st++;}
static int f_ev(mod*m,ev*e){inject(.5f);return 0;}

/* META */
#define MI 32
#define MH 128
#define MO 8
#define MS 5
#define MT 100
typedef struct{float*ih,*ho,*bh,*bo;}net;
typedef struct{float*x[MS],*y[MS];int n;}task;
static net base,fast;static task tasks[MT];
static float relu(float x){return x>0?x:0;}
static float sigm(float x){return 1/(1+expf(-x));}
static void fwd(float*x,float*o,net*m){float h[MH];for(int i=0;i<MH;i++){float s=m->bh[i];for(int j=0;j<MI;j++)s+=x[j]*m->ih[j*MH+i];h[i]=relu(s);}for(int i=0;i<MO;i++){float s=m->bo[i];for(int j=0;j<MH;j++)s+=h[j]*m->ho[j*MO+i];o[i]=sigm(s);}}
static float loss(float*p,float*t,int n){float l=0;for(int i=0;i<n;i++){float d=p[i]-t[i];l+=d*d;}return l/n;}
static void cpy(net*d,net*s){memcpy(d->ih,s->ih,MI*MH*4);memcpy(d->ho,s->ho,MH*MO*4);memcpy(d->bh,s->bh,MH*4);memcpy(d->bo,s->bo,MO*4);}
static float inner(task*t,net*m,net*a){cpy(a,m);for(int st=0;st<5;st++){float gi[MI*MH]={0},gh[MH*MO]={0},gbh[MH]={0},gbo[MO]={0};for(int s=0;s<t->n;s++){float o[MO],h[MH];for(int i=0;i<MH;i++){float sm=a->bh[i];for(int j=0;j<MI;j++)sm+=t->x[s][j]*a->ih[j*MH+i];h[i]=relu(sm);}for(int i=0;i<MO;i++){float sm=a->bo[i];for(int j=0;j<MH;j++)sm+=h[j]*a->ho[j*MO+i];o[i]=sigm(sm);}for(int i=0;i<MO;i++){float d=2*(o[i]-t->y[s][i]);gbo[i]+=d;for(int j=0;j<MH;j++)gh[j*MO+i]+=d*h[j];}}for(int i=0;i<MI*MH;i++)a->ih[i]-=MLR*gi[i];for(int i=0;i<MH*MO;i++)a->ho[i]-=MLR*gh[i];for(int i=0;i<MH;i++)a->bh[i]-=MLR*gbh[i];for(int i=0;i<MO;i++)a->bo[i]-=MLR*gbo[i];}return loss(t->x[0],t->y[0],MO);}
static void meta_step(void){int ti=rand()%MT;task*t=&tasks[ti];net orig;orig.ih=malloc(MI*MH*4);orig.ho=malloc(MH*MO*4);orig.bh=malloc(MH*4);orig.bo=malloc(MO*4);cpy(&orig,&base);float al=inner(t,&base,&fast);for(int i=0;i<MI*MH;i++)base.ih[i]+=OLR*(fast.ih[i]-orig.ih[i]);for(int i=0;i<MH*MO;i++)base.ho[i]+=OLR*(fast.ho[i]-orig.ho[i]);for(int i=0;i<MH;i++)base.bh[i]+=OLR*(fast.bh[i]-orig.bh[i]);for(int i=0;i<MO;i++)base.bo[i]+=OLR*(fast.bo[i]-orig.bo[i]);free(orig.ih);free(orig.ho);free(orig.bh);free(orig.bo);}
static void meta_init(void){base.ih=calloc(MI*MH,4);base.ho=calloc(MH*MO,4);base.bh=calloc(MH,4);base.bo=calloc(MO,4);fast.ih=calloc(MI*MH,4);fast.ho=calloc(MH*MO,4);fast.bh=calloc(MH,4);fast.bo=calloc(MO,4);float sc=sqrtf(2.f/MI);for(int i=0;i<MI*MH;i++)base.ih[i]=((float)rand()/RAND_MAX-.5f)*2*sc;sc=sqrtf(2.f/MH);for(int i=0;i<MH*MO;i++)base.ho[i]=((float)rand()/RAND_MAX-.5f)*2*sc;for(int i=0;i<MT;i++){tasks[i].n=MS;for(int s=0;s<MS;s++){tasks[i].x[s]=calloc(MI,4);tasks[i].y[s]=calloc(MO,4);for(int j=0;j<MI;j++)tasks[i].x[s][j]=(float)rand()/RAND_MAX;for(int j=0;j<MO;j++)tasks[i].y[s][j]=(float)rand()/RAND_MAX;}}}
static int mt_tk(mod*m){meta_step();return 0;}

/* HYPER-EVOLUTION */
#define ISL 8
#define POP 32
#define GEN 64
#define ELT 4
#define MIG 4
#define PRED 16
typedef struct{float g[GEN];float fit,spd,mem;}gnm;
static gnm isl[ISL][POP],prd[PRED];static int gen=0;static float epi[6]={1,1,1,1,1,1};
static float _fit(gnm*g){float s=0;for(int i=0;i<GEN;i++)s+=g->g[i]*g->g[i];return 1/(1+sqrtf(s));}
static float _spd(gnm*g){int l=0;for(int i=0;i<GEN;i++)if(g->g[i]>0.5f)l++;return 1.0f/(1+l);}
static float _mem(gnm*g){float s=0;for(int i=0;i<GEN;i++)s+=fabsf(g->g[i]);return 1.0f/(1+s);}
static int pick_mut(void){float sum=0;for(int i=0;i<6;i++)sum+=epi[i];float r=(float)rand()/RAND_MAX*sum,c=0;for(int i=0;i<6;i++){c+=epi[i];if(r<=c)return i;}return 0;}
static void mutate(gnm*g){float old_f=g->fit;int type=pick_mut();for(int i=0;i<GEN;i++)if((float)rand()/RAND_MAX<0.15f)g->g[i]+=((float)rand()/RAND_MAX-0.5f)*0.25f;g->fit=_fit(g);g->spd=_spd(g);g->mem=_mem(g);if(g->fit>old_f)epi[type]*=1.2f;else epi[type]*=0.8f;}
static void hgt(gnm*p){for(int i=0;i<POP;i++)if((float)rand()/RAND_MAX<0.2f){int d=rand()%POP,r=rand()%POP;if(p[d].fit>p[r].fit){int st=rand()%GEN,ln=1+rand()%(GEN-st);memcpy(p[r].g+st,p[d].g+st,ln*4);}}}
static void eval_pop(gnm*p){for(int i=0;i<POP;i++){p[i].fit=_fit(&p[i]);p[i].spd=_spd(&p[i]);p[i].mem=_mem(&p[i]);}}
static void evolve(gnm*p){for(int i=0;i<POP-1;i++)for(int j=i+1;j<POP;j++)if(p[i].fit<p[j].fit){gnm t=p[i];p[i]=p[j];p[j]=t;}gnm np[POP];memcpy(np,p,ELT*sizeof(gnm));for(int i=ELT;i<POP;i++){int a=rand()%POP,b=rand()%POP;gnm*pa=p[a].fit>p[b].fit?&p[a]:&p[b];memcpy(&np[i],pa,sizeof(gnm));mutate(&np[i]);}memcpy(p,np,sizeof(gnm)*POP);hgt(p);eval_pop(p);}
static void migrate(void){if(gen%10)return;for(int i=0;i<ISL;i++){int to=(i+1)%ISL;for(int m=0;m<MIG;m++){int w=0;for(int j=1;j<POP;j++)if(isl[to][j].fit<isl[to][w].fit)w=j;memcpy(&isl[to][w],&isl[i][m],sizeof(gnm));}}}
static void coevolve(void){if(gen%5)return;for(int p=0;p<PRED;p++){mutate(&prd[p]);gnm*best=&isl[0][0];for(int i=0;i<ISL;i++)for(int j=0;j<POP;j++)if(isl[i][j].fit>best->fit)best=&isl[i][j];best->fit-=prd[p].fit*0.1f;}}
static int he_tk(mod*m){for(int i=0;i<ISL;i++)evolve(isl[i]);migrate();coevolve();gen++;return 0;}
static void hyper_init(void){srand(time(0));for(int i=0;i<ISL;i++)for(int j=0;j<POP;j++){for(int k=0;k<GEN;k++)isl[i][j].g[k]=(float)rand()/RAND_MAX-0.5f;eval_pop(isl[i]);}for(int p=0;p<PRED;p++){for(int k=0;k<GEN;k++)prd[p].g[k]=(float)rand()/RAND_MAX-0.5f;prd[p].fit=_fit(&prd[p]);}}

/* DISTILL */
#define D_IN 64
#define D_HID 128
#define D_OUT 256
#define TEMP 4.0f
#define ALPHA 0.9f
typedef struct{float W1[D_IN][D_HID],b1[D_HID],W2[D_HID][D_OUT],b2[D_OUT],h[D_HID],logits[D_OUT];}Student;
typedef struct{float m_W1[D_IN][D_HID],v_W1[D_IN][D_HID],m_b1[D_HID],v_b1[D_HID],m_W2[D_HID][D_OUT],v_W2[D_HID][D_OUT],m_b2[D_OUT],v_b2[D_OUT];}Adam;
static Student stu,tea;static Adam adam;
static void fwd_stu(Student*s,const float*x){for(int i=0;i<D_HID;i++){float sum=s->b1[i];for(int j=0;j<D_IN;j++)sum+=x[j]*s->W1[j][i];s->h[i]=sum>0?sum:0;}for(int i=0;i<D_OUT;i++){float sum=s->b2[i];for(int j=0;j<D_HID;j++)sum+=s->h[j]*s->W2[j][i];s->logits[i]=sum;}}
static void distill_update(const float*x,const float*t_logits,const float*hard){float T=TEMP,alpha=ALPHA,lr=0.001f;fwd_stu(&stu,x);float prob_s[D_OUT],prob_t[D_OUT],max_s=stu.logits[0],max_t=t_logits[0];for(int i=1;i<D_OUT;i++){if(stu.logits[i]>max_s)max_s=stu.logits[i];if(t_logits[i]>max_t)max_t=t_logits[i];}float sum_s=0,sum_t=0;for(int i=0;i<D_OUT;i++){prob_s[i]=expf((stu.logits[i]-max_s)/T);prob_t[i]=expf((t_logits[i]-max_t)/T);sum_s+=prob_s[i];sum_t+=prob_t[i];}for(int i=0;i<D_OUT;i++){prob_s[i]/=sum_s;prob_t[i]/=sum_t;}float grad[D_OUT];for(int i=0;i<D_OUT;i++)grad[i]=alpha*T*(prob_s[i]-prob_t[i])+(1-alpha)*(prob_s[i]-hard[i]);float d_h[D_HID]={0};for(int j=0;j<D_HID;j++){for(int i=0;i<D_OUT;i++)d_h[j]+=grad[i]*stu.W2[j][i];if(stu.h[j]<=0)d_h[j]=0;}for(int j=0;j<D_HID;j++)for(int i=0;i<D_OUT;i++){float g=grad[i]*stu.h[j];adam.m_W2[j][i]=.9f*adam.m_W2[j][i]+.1f*g;adam.v_W2[j][i]=.999f*adam.v_W2[j][i]+.001f*g*g;stu.W2[j][i]-=lr*adam.m_W2[j][i]/(sqrtf(adam.v_W2[j][i])+1e-7f);}for(int i=0;i<D_OUT;i++){float g=grad[i];adam.m_b2[i]=.9f*adam.m_b2[i]+.1f*g;adam.v_b2[i]=.999f*adam.v_b2[i]+.001f*g*g;stu.b2[i]-=lr*adam.m_b2[i]/(sqrtf(adam.v_b2[i])+1e-7f);}for(int i=0;i<D_IN;i++)for(int j=0;j<D_HID;j++){float g=d_h[j]*x[i];adam.m_W1[i][j]=.9f*adam.m_W1[i][j]+.1f*g;adam.v_W1[i][j]=.999f*adam.v_W1[i][j]+.001f*g*g;stu.W1[i][j]-=lr*adam.m_W1[i][j]/(sqrtf(adam.v_W1[i][j])+1e-7f);}for(int j=0;j<D_HID;j++){float g=d_h[j];adam.m_b1[j]=.9f*adam.m_b1[j]+.1f*g;adam.v_b1[j]=.999f*adam.v_b1[j]+.001f*g*g;stu.b1[j]-=lr*adam.m_b1[j]/(sqrtf(adam.v_b1[j])+1e-7f);}float decay=0.999f;for(int i=0;i<D_IN;i++)for(int j=0;j<D_HID;j++)tea.W1[i][j]=decay*tea.W1[i][j]+(1-decay)*stu.W1[i][j];for(int j=0;j<D_HID;j++)tea.b1[j]=decay*tea.b1[j]+(1-decay)*stu.b1[j];for(int j=0;j<D_HID;j++)for(int i=0;i<D_OUT;i++)tea.W2[j][i]=decay*tea.W2[j][i]+(1-decay)*stu.W2[j][i];for(int i=0;i<D_OUT;i++)tea.b2[i]=decay*tea.b2[i]+(1-decay)*stu.b2[i];}
static int ds_tk(mod*m){float x[D_IN],t_log[D_OUT],hard[D_OUT];for(int i=0;i<D_IN;i++)x[i]=(float)rand()/RAND_MAX;for(int i=0;i<D_OUT;i++)t_log[i]=((float)rand()/RAND_MAX-.5f)*10;memset(hard,0,sizeof(hard));hard[rand()%D_OUT]=1;distill_update(x,t_log,hard);return 0;}
static void dist_init(void){float sc1=sqrtf(2.f/D_IN),sc2=sqrtf(2.f/D_HID);for(int i=0;i<D_IN;i++)for(int j=0;j<D_HID;j++)stu.W1[i][j]=((float)rand()/RAND_MAX-.5f)*2*sc1;for(int j=0;j<D_HID;j++)for(int i=0;i<D_OUT;i++)stu.W2[j][i]=((float)rand()/RAND_MAX-.5f)*2*sc2;memcpy(&tea,&stu,sizeof(Student));memset(&adam,0,sizeof(adam));}

/* ZeRO */
#define ZN (256*1024*1024)
#define ZW 64
typedef struct{float*p,*g;int N,rank,W;int*hist,hptr,hlen,*acnt;float*res,*m,*v,th,*cbuf;int cmax;float lr,b1,b2,clip;int*ver,*own,*use,*dead;int dcnt,*last_hb;float sa;int step;}ZeRO;
static ZeRO z;static inline float rf(void){return(float)rand()/RAND_MAX-0.5f;}
static void z_init(int N,int rank,int W){z.N=N;z.rank=rank;z.W=W;z.p=calloc(N,4);z.g=calloc(N,4);z.hist=calloc(256,4);z.hlen=256;z.acnt=calloc(N,4);z.res=calloc(N,4);z.m=calloc(N,4);z.v=calloc(N,4);z.th=0.0005f;z.cmax=N/10;z.cbuf=malloc(z.cmax*4);z.ver=calloc(N,4);z.own=malloc(N*4);z.use=calloc(N,4);z.dead=calloc(W,4);z.last_hb=calloc(W,4);z.lr=0.001f;z.b1=0.9f;z.b2=0.999f;z.clip=1.0f;}
static void z_prec(int pid){z.hist[z.hptr]=pid;z.hptr=(z.hptr+1)%z.hlen;z.acnt[pid]++;}
static int* z_pref(int*cnt){if(z.hptr<3){*cnt=0;return NULL;}int p0=z.hist[(z.hptr-3+z.hlen)%z.hlen],p1=z.hist[(z.hptr-2+z.hlen)%z.hlen],p2=z.hist[(z.hptr-1+z.hlen)%z.hlen];int*sc=calloc(z.N,sizeof(int));for(int i=0;i<z.hlen-3;i++){int a=z.hist[i],b=z.hist[i+1],c=z.hist[i+2];if(a==p0&&b==p1&&c==p2)sc[z.hist[i+3]]++;}int*pr=malloc(ZW*sizeof(int));*cnt=0;for(int j=0;j<ZW&&j<z.N;j++){int best=-1,bs=0;for(int p=0;p<z.N;p++)if(sc[p]>bs){bs=sc[p];best=p;}if(best>=0&&bs>0){pr[(*cnt)++]=best;sc[best]=0;}}free(sc);return pr;}
static int z_compress(float*g,float*idx){int snt=0;for(int i=0;i<z.N;i++){z.res[i]+=g[i];z.m[i]=z.m[i]*0.9f+z.res[i]*0.1f;float v=z.m[i];if(fabsf(v)>z.th&&snt<z.cmax){z.cbuf[snt]=v;idx[snt]=(float)i;snt++;z.m[i]=0;z.res[i]=0;}}if(snt<z.N*0.0005f*0.5f)z.th*=0.9f;else if(snt>z.N*0.0005f*2.0f)z.th*=1.1f;return snt;}
static float z_stale(int pid,float g){int vd=z.ver[pid];z.sa=z.sa*0.99f+vd*0.01f;return g*expf(-0.1f*vd);}
static int z_migrate(int pid){float rate=(float)z.use[pid]/(z.step+1);if(rate>100&&z.own[pid]!=z.rank)return 1;if(rate<10&&z.own[pid]==z.rank)return 2;return 0;}
static void z_allred(float*d,int n){int alive=z.W-z.dcnt;if(alive>0)for(int i=0;i<n;i++)d[i]/=alive;}
static void z_fail(int rank){for(int i=0;i<z.dcnt;i++)if(z.dead[i]==rank)return;z.dead[z.dcnt++]=rank;for(int i=0;i<z.N;i++){if(z.own[i]==rank){int t=(rank+1+i)%z.W;while(1){int dead=0;for(int j=0;j<z.dcnt;j++)if(z.dead[j]==t){dead=1;break;}if(!dead)break;t=(t+1)%z.W;}z.own[i]=t;}}}
static void z_step(void){if(!z.p)return;for(int i=0;i<z.N;i++)z.g[i]=rf()*0.001f;float gn=0;for(int i=0;i<z.N;i++)gn+=z.g[i]*z.g[i];gn=sqrtf(gn);if(gn>z.clip){float s=z.clip/gn;for(int i=0;i<z.N;i++)z.g[i]*=s;}if(gn>z.clip)z.clip*=1.01f;else z.clip*=0.999f;float*idx=malloc(z.N*sizeof(float));int cnt=z_compress(z.g,idx);z_allred(z.cbuf,cnt);for(int i=0;i<cnt;i++){int pid=(int)idx[i];float g=z_stale(pid,z.cbuf[i]);z.m[pid]=z.m[pid]*z.b1+g*(1-z.b1);z.v[pid]=z.v[pid]*z.b2+g*g*(1-z.b2);z.p[pid]-=z.lr*z.m[pid]/(sqrtf(z.v[pid])+1e-7f);z.ver[pid]++;z_prec(pid);z.use[pid]++;}int pc;int*pr=z_pref(&pc);if(pr){for(int i=0;i<pc;i++){if(z.own[pr[i]]!=z.rank){};}free(pr);}for(int i=0;i<cnt;i++){int pid=(int)idx[i];int act=z_migrate(pid);if(act==1)z.own[pid]=z.rank;else if(act==2)z.own[pid]=(z.rank+1)%z.W;}for(int i=0;i<z.W;i++){if(z.last_hb[i]+100<z.step&&i!=z.rank)z_fail(i);}z.last_hb[z.rank]=z.step;free(idx);z.step++;}

/* QUANTUM FOAM */
#define QP 16
#define QT (QP*QP*QP)
#define QW 64
#define QF 6
typedef struct{complex float amp;float curv;int worms[QW];float wght[QW];int wcnt;}QCell;
typedef struct{QCell cells[QT];complex float screen[QF][QP*QP];float lambda,weights[8];int active;uint64_t age;int step;}QFoam;
static QFoam q;
static inline int qi(int x,int y,int z){return(z*QP+y)*QP+x;}
static void q_init(void){for(int i=0;i<QT;i++){float theta=rf()*2*M_PI,phi=rf()*M_PI;q.cells[i].amp=cosf(theta/2)+sinf(theta/2)*(cosf(phi)+I*sinf(phi));float n=cabsf(q.cells[i].amp);if(n>1e-7f)q.cells[i].amp/=n;}q.lambda=0.001f;for(int u=0;u<8;u++)q.weights[u]=1.0f/8;}
static void q_gate(QCell*c,int t){complex float a=c->amp,b=c->amp*I;switch(t){case 1:c->amp=(a+b)/sqrtf(2);break;case 2:c->amp=b;break;case 3:c->amp=-a;break;}}
static void q_entangle(QCell*c1,QCell*c2){float p=cabsf(c1->amp)*cabsf(c1->amp);if(rf()<p){complex float t=c2->amp;c2->amp=c1->amp;c1->amp=t;}}
static void q_wormhole(QCell*a,QCell*b,float w){if(a->wcnt<QW&&b->wcnt<QW){int ia=a-q.cells,ib=b-q.cells;a->worms[a->wcnt]=ib;a->wght[a->wcnt]=w;a->wcnt++;b->worms[b->wcnt]=ia;b->wght[b->wcnt]=w;b->wcnt++;}}
static void q_gravity(void){for(int i=0;i<QT;i++){QCell*c=&q.cells[i];float pot=0;int x=i%QP,y=(i/QP)%QP,z=i/(QP*QP);int n[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};for(int k=0;k<6;k++){int nx=(x+n[k][0]+QP)%QP,ny=(y+n[k][1]+QP)%QP,nz=(z+n[k][2]+QP)%QP;pot+=q.cells[qi(nx,ny,nz)].curv;}for(int w=0;w<c->wcnt;w++)pot+=q.cells[c->worms[w]].curv*c->wght[w];c->curv=0.9f*c->curv+0.1f*pot;}}
static void q_screen(void){for(int f=0;f<QF;f++){complex float*s=q.screen[f];for(int i=0;i<QP;i++)for(int j=0;j<QP;j++){int cell;if(f==0)cell=qi(i,j,0);else if(f==1)cell=qi(i,j,QP-1);else if(f==2)cell=qi(0,i,j);else if(f==3)cell=qi(QP-1,i,j);else if(f==4)cell=qi(i,0,j);else cell=qi(i,QP-1,j);s[i*QP+j]=q.cells[cell].amp;}}}
static void q_decohere(void){float r=rf()+0.5f,cum=0;for(int u=0;u<8;u++){cum+=q.weights[u];if(r<=cum){q.active=u;break;}}q.weights[q.active]*=1.1f;float s=0;for(int u=0;u<8;u++)s+=q.weights[u];for(int u=0;u<8;u++)q.weights[u]/=s;}
static void q_learn(QCell*c,float*data,int n){float base=0;for(int i=0;i<n;i++)base+=data[i]*cabsf(c->amp);float pert=0.001f;complex float orig=c->amp;c->amp+=pert*(rf()+I*rf());float newv=0;for(int i=0;i<n;i++)newv+=data[i]*cabsf(c->amp);float grad=(newv-base)/pert;c->amp=orig+0.01f*grad;}
static void q_step(void){for(int i=0;i<QT;i++){q_gate(&q.cells[i],rand()%4);if(i%10==0){int j=rand()%QT;if(i!=j)q_entangle(&q.cells[i],&q.cells[j]);}}q_gravity();for(int i=0;i<QT;i++)for(int j=i+1;j<QT;j++){float ov=cabsf(q.cells[i].amp+q.cells[j].amp);if(ov>0.9f)q_wormhole(&q.cells[i],&q.cells[j],ov);}q_screen();q_decohere();q.age++;}
static int qf_tk(mod*m){if(q.step==0){q_init();}q_step();if(q.step%10==0){float d[4]={rf(),rf(),rf(),rf()};q_learn(&q.cells[rand()%QT],d,4);}q.step++;return 0;}

/* MAIN */
int main(void){srand(time(0));pal*p=pa_new();k_init(p);k_reg("MixedPrecision",mpi,mpt,0,0);k_reg("PlasmaField",0,0,f_ev,0);meta_init();k_reg("MetaLearn",0,mt_tk,0,0);hyper_init();k_reg("HyperEvo",0,he_tk,0,0);dist_init();k_reg("Distill",0,ds_tk,0,0);z_init(10000000,0,8);k_reg("ZeRO",0,(int(*)(mod*))z_step,0,0);k_reg("QuantumFoam",0,qf_tk,0,0);for(int i=0;i<CC;i++){g.c[i].r=(float)rand()/RAND_MAX*.1f;g.c[i].T=.01f;g.c[i].q=((float)rand()/RAND_MAX-.5f)*.1f;g.c[i].B=.01f;}for(int t=0;t<10000;t++){step();uint64_t pl[4]={0};ev_emit(0x20,0,0xFFFFFFFF,pl,P_NORM);k_tick();p->s(50);}k.rn=0;pthread_join(k.et,0);return 0;}