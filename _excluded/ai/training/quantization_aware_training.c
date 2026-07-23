/*
 * LEVIATHAN NOÖSPHERE v3.0 — Квантово-гравитационное самообучение
 * Встраиваемый модуль STYX. Мемы учатся через perturb & observe.
 * Метрика динамически вычисляется из тензора Эйнштейна.
 */
#include "../../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <complex.h>

#define PSIZE       16
#define PTOTAL      (PSIZE*PSIZE*PSIZE)
#define MAXMEMES    128
#define FACES       6

typedef struct { float T[4][4], charge, spin; } Tensor;
typedef struct {
    int id; complex float amp; float mass, charge, spin;
    float pos[3], mom[3], fit; int gen, parent;
} Meme;
typedef struct { Tensor t; complex float holo; float curv, ent; int mlist[MAXMEMES]; int mcnt; } Cell;
typedef struct { complex float surf[PSIZE*PSIZE]; float info; } HoloScreen;
typedef struct {
    Cell lattice[PTOTAL]; HoloScreen screen[FACES];
    Meme memes[MAXMEMES]; int mcnt;
    float metric[PTOTAL][4][4]; float lr; uint64_t age; int step;
} Noosphere;

static Noosphere ns;

static inline float rndf(void){return (float)rand()/RAND_MAX-0.5f;}
static inline float sigmoid(float x){return 1/(1+expf(-x));}

/* инициализация тензора из данных */
static void tensor_from_data(Tensor *t, float *f){
    t->T[0][0]=f[0]*f[0]; t->T[0][1]=f[1]; t->T[0][2]=f[2]; t->T[0][3]=f[3];
    t->T[1][1]=f[4]; t->T[1][2]=f[5]; t->T[1][3]=f[6]; t->T[2][2]=f[7];
    t->T[2][3]=f[8]; t->T[3][3]=f[9]; t->charge=f[10]; t->spin=f[11];
}

/* рождение мема */
static Meme meme_birth(Cell *c, int gen){
    Meme m; m.id=ns.mcnt++; m.amp=1+0*I;
    m.mass=c->t.T[0][0]*0.1f; m.charge=c->t.charge; m.spin=c->t.spin;
    int idx=c-ns.lattice;
    m.pos[0]=idx%PSIZE; m.pos[1]=(idx/PSIZE)%PSIZE; m.pos[2]=idx/(PSIZE*PSIZE);
    m.mom[0]=c->t.T[0][1]; m.mom[1]=c->t.T[0][2]; m.mom[2]=c->t.T[0][3];
    m.fit=0.1f; m.gen=gen; m.parent=-1;
    return m;
}

/* обновление метрики */
static void update_metric(Cell *c, int idx){
    for(int i=0;i<4;i++) for(int j=0;j<4;j++)
        ns.metric[idx][i][j]=(i==j)?1.0f:0.0f;
    ns.metric[idx][0][0]=1.0f-2.0f*c->t.T[0][0]*ns.lr;
    ns.metric[idx][1][1]=1.0f+2.0f*c->t.T[1][1]*ns.lr;
    ns.metric[idx][2][2]=1.0f+2.0f*c->t.T[2][2]*ns.lr;
    ns.metric[idx][3][3]=1.0f+2.0f*c->t.T[3][3]*ns.lr;
}

/* движение мема */
static void meme_move(Meme *m){
    int idx=((int)m->pos[2]*PSIZE+(int)m->pos[1])*PSIZE+(int)m->pos[0];
    for(int d=0;d<3;d++){
        m->mom[d]*=0.99f;
        float grad=ns.lattice[(idx+1)%PTOTAL].curv-ns.lattice[(idx-1+PTOTAL)%PTOTAL].curv;
        m->mom[d]+=grad*0.01f;
        m->pos[d]+=ns.metric[idx][d][d]*m->mom[d];
        if(m->pos[d]<0)m->pos[d]+=PSIZE;
        if(m->pos[d]>=PSIZE)m->pos[d]-=PSIZE;
    }
}

/* слияние мемов */
static Meme meme_fusion(Meme *a, Meme *b){
    Meme c; c.id=ns.mcnt++;
    c.amp=a->amp*b->amp; c.mass=a->mass+b->mass;
    c.charge=(a->charge*a->mass+b->charge*b->mass)/(a->mass+b->mass+1e-7f);
    c.spin=(a->spin+b->spin)*0.5f;
    for(int d=0;d<3;d++){
        c.pos[d]=(a->pos[d]*a->mass+b->pos[d]*b->mass)/(a->mass+b->mass+1e-7f);
        c.mom[d]=(a->mom[d]+b->mom[d])*0.5f;
    }
    c.fit=(a->fit+b->fit)*0.5f+0.01f;
    c.gen=(a->gen>b->gen?a->gen:b->gen)+1; c.parent=a->id;
    return c;
}

/* голографический экран */
static void update_screen(int face){
    HoloScreen *s=&ns.screen[face]; s->info=0;
    for(int i=0;i<PSIZE;i++) for(int j=0;j<PSIZE;j++){
        int idx;
        switch(face){
            case 0: idx=(0)*PSIZE*PSIZE+j*PSIZE+i; break;
            case 1: idx=(PSIZE-1)*PSIZE*PSIZE+j*PSIZE+i; break;
            case 2: idx=j*PSIZE*PSIZE+(0)*PSIZE+i; break;
            case 3: idx=j*PSIZE*PSIZE+(PSIZE-1)*PSIZE+i; break;
            case 4: idx=j*PSIZE*PSIZE+i*PSIZE+(0); break;
            default: idx=j*PSIZE*PSIZE+i*PSIZE+(PSIZE-1); break;
        }
        s->surf[i*PSIZE+j]=ns.lattice[idx].t.T[0][0]+ns.lattice[idx].t.T[0][1]*I;
        s->info+=cabsf(s->surf[i*PSIZE+j]);
    }
}

/* обучение мема */
static void meme_learn(Meme *m, float *data, int n){
    float base=0; for(int i=0;i<n;i++) base+=data[i]*m->mass;
    float pert=0.001f;
    for(int d=0;d<3;d++){
        float orig=m->mom[d];
        m->mom[d]+=pert*rndf();
        float newv=0; for(int i=0;i<n;i++) newv+=data[i]*m->mass;
        float grad=(newv-base)/pert;
        m->mom[d]=orig+0.01f*grad;
    }
}

/* шаг ноосферы */
static void noosphere_step(void){
    for(int i=0;i<PTOTAL;i++){
        Cell *c=&ns.lattice[i];
        c->t.T[0][0]+=rndf()*0.01f;
        c->ent=-logf(cabsf(c->holo)+1e-7f);
    }
    for(int i=0;i<ns.mcnt;i++) meme_move(&ns.memes[i]);
    for(int i=0;i<ns.mcnt;i++){
        for(int j=i+1;j<ns.mcnt;j++){
            float dist=0;
            for(int d=0;d<3;d++){float dx=ns.memes[i].pos[d]-ns.memes[j].pos[d];dist+=dx*dx;}
            if(dist<0.5f&&ns.mcnt<MAXMEMES-1){
                ns.memes[ns.mcnt]=meme_fusion(&ns.memes[i],&ns.memes[j]);
                ns.memes[i].amp=0; ns.memes[j].amp=0; ns.mcnt++;
            }
        }
    }
    for(int f=0;f<FACES;f++) update_screen(f);
    for(int i=0;i<PTOTAL;i++){
        Cell *c=&ns.lattice[i];
        c->curv=c->t.T[0][0]+c->t.T[1][1]+c->t.T[2][2]+c->t.T[3][3];
        update_metric(c,i);
    }
    ns.age++;
}

/* tick модуля STYX */
static int ns_tick(mod *m){
    if(ns.step==0){
        ns.lr=0.01f; ns.mcnt=0;
        for(int i=0;i<16;i++){
            int idx=rand()%PTOTAL;
            float f[12]; for(int k=0;k<12;k++) f[k]=(float)rand()/RAND_MAX;
            tensor_from_data(&ns.lattice[idx].t,f);
            if(ns.mcnt<MAXMEMES) ns.memes[ns.mcnt]=meme_birth(&ns.lattice[idx],0), ns.mcnt++;
        }
    }
    noosphere_step();
    if(ns.step%10==0&&ns.mcnt>0){
        float dummy[4]={rndf(),rndf(),rndf(),rndf()};
        meme_learn(&ns.memes[rand()%ns.mcnt],dummy,4);
    }
    ns.step++;
    return 0;
}

/* регистрация модуля */
void noosphere_init(void){
    extern int styx_register_module(const char*,...);
    styx_register_module("Noosphere",NULL,ns_tick,NULL,NULL);
}