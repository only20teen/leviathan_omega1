#include "../include/leviathan.h"
/* ages.c — Aging evolutionary search.
 * Each individual has an age; older individuals are penalized to
 * encourage diversity and exploration. */
typedef struct{float fitness;int age;int*params;}aged_indiv;
void lv_ages_step(aged_indiv*pop,int n,float age_penalty){
 for(int i=0;i<n;i++){pop[i].age++;pop[i].fitness-=pop[i].age*age_penalty;}
}
void lv_ages_reset_age(aged_indiv*ind){ind->age=0;}
