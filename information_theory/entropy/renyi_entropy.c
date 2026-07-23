#include "../include/leviathan.h"
/* renyi_entropy.c — Rényi entropy of order α. */
extern double lv_renyi_entropy(const double*,int,double);
double lv_min_entropy(const double*p,int n){double mx=0;for(int i=0;i<n;i++)if(p[i]>mx)mx=p[i];return -log2(mx);}
double lv_collision_entropy(const double*p,int n){double s=0;for(int i=0;i<n;i++)s+=p[i]*p[i];return -log2(s);}
double lv_renyi_general(const double*p,int n,double alpha){return lv_renyi_entropy(p,n,alpha);}
double lv_entropy_rate(const double*p_cond,int states){return lv_shannon_entropy(p_cond,states);}
