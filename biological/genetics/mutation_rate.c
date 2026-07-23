#include "../include/leviathan.h"
/* mutation_rate.c — pathogen mutation rate modeling. */
typedef struct{double mutation_rate_per_base_per_gen;int genome_size;int replication_cycles;}mut_model;
double lv_expected_mutations(const mut_model*m){return m->mutation_rate_per_base_per_gen*m->genome_size*m->replication_cycles;}
double lv_antigenic_drift(const mut_model*m,double initial_efficacy){
 /* each mutation reduces vaccine efficacy by ~0.01% */ double n=lv_expected_mutations(m);
 return initial_efficacy*pow(0.9999,n);
}
double lv_substitution_rate(double gen_time_h,double rate_per_replication){
 return rate_per_replication/gen_time_h;
}
