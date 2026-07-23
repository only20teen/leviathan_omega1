#include "../include/leviathan.h"
/* knockoff.c — active-learning knockoff net (Tramer 2016).
 * Query victim model on adversarially-selected inputs, train surrogate. */
typedef float(*victim_t)(const float*,int);
void lv_knockoff_step(float*surrogate_w,const float*x,int n,int label,float lr,victim_t victim){
 /* query victim on x and a near-neighbor, use disagreement for active selection */
 float x_pert[1024];for(int i=0;i<n&&i<1024;i++)x_pert[i]=x[i]+0.01f;
 int v1=(int)victim(x,0),v2=(int)victim(x_pert,0);
 if(v1==v2){/* low disagreement — skip */return;}
 /* train surrogate with label v1 */ for(int i=0;i<n;i++)surrogate_w[i]-=lr*(v1-label)*x[i];
}
