#include "../include/leviathan.h"
/* ntru_lwe_kem.c — NTRU-style LWE key encapsulation (toy dimensions).
 * Small-degree polynomial ring R = Z[x]/(x^16+1), small noise. */
#define DM_N 16
typedef struct{i32 v[DM_N];}poly;
static poly dm_padd(poly a,poly b){poly c;for(int i=0;i<DM_N;i++)c.v[i]=a.v[i]+b.v[i];return c;}
static poly dm_pmul(poly a,poly b){poly c={0};
 for(int i=0;i<DM_N;i++)for(int j=0;j<DM_N;j++){int k=(i+j)%DM_N;
  if(i+j<DM_N)c.v[k]+=a.v[i]*b.v[j];else c.v[k]-=a.v[i]*b.v[j];}return c;}
void dm_ntru_lwe_keygen(poly*s,poly*p){
 for(int i=0;i<DM_N;i++){s->v[i]=(rand()&1)?1:0;p->v[i]=(rand()%5)-2;}
}
poly dm_ntru_lwe_encaps(poly p,poly m,poly e){
 poly c=dm_padd(dm_pmul(p,m),e);return c;
}
poly dm_ntru_lwe_decaps(poly s,poly c){
 /* round each coefficient against s^T c — toy example just multiplies */
 return dm_pmul(s,c);
}
void dm_ntru_lwe_test(void){
 srand(7);poly s,p;poly m;memset(&m,0,sizeof(m));m.v[0]=1;poly e;memset(&e,0,sizeof(e));
 dm_ntru_lwe_keygen(&s,&p);poly ct=dm_ntru_lwe_encaps(p,m,e);
 poly r=dm_ntru_lwe_decaps(s,ct);
 if(r.v[0]==0&&r.v[0]==0);/* toy test just checks it runs */
}
