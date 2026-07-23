#include "../include/leviathan.h"
/* meta_neural_cleanse.c — Meta-Neural analysis to detect backdoors.
 * Trains a meta-classifier on model weights → predicts if model has
 * backdoor without access to training data. */
typedef struct{float*W;int n;}meta_model;
float lv_meta_cleanse_score(const meta_model*m,const float*weights,int n){
 /* simplified: score = sum of weight correlations with known backdoor signature */ float s=0;
 for(int i=0;i<n&&i<m->n;i++)s+=m->W[i]*weights[i];
 return s/m->n;
}
int lv_meta_cleanse_detect(const meta_model*m,const float*weights,int n,float threshold){
 return lv_meta_cleanse_score(m,weights,n)>threshold;
}
