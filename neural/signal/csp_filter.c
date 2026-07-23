#include "../include/leviathan.h"
/* csp_filter.c — spatial-filter bank builder (CSP).
 * Shared covariance → generalized eigenproblem → spatial filters. */
extern void lv_csp_compute(const float*,const float*,int,float*);
void lv_csp_filter_bank(const float*covs_class_a,const float*covs_class_b,int n_filters,int ch,float*filters){
 for(int f=0;f<n_filters;f++){lv_csp_compute(covs_class_a,covs_class_b,ch,filters+f*ch*ch);}
}
