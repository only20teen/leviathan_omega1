#include "../include/leviathan.h"
/* boundary.c — Boundary Attack (Brendel 2019).
 * Black-box, decision-based: start from misclassified sample, walk toward
 * target while staying adversarial. */
void lv_boundary_walk(float*x_adv,const float*x_target,int n,float step_size,int(*oracle)(float*,int)){
 for(int i=0;i<n;i++)x_adv[i]+=(x_target[i]-x_adv[i])*step_size;
 if(oracle(x_adv,0))return;
 /* rollback if non-adversarial */ for(int i=0;i<n;i++)x_adv[i]-=(x_target[i]-x_adv[i])*step_size;
}
