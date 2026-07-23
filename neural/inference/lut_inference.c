#include "../include/leviathan.h"
/* lut_inference.c — BNN LUT inference.
 * For Binary Neural Networks: weights are ±1, activations binarized.
 * Each group of 4 inputs is computed via a 16-entry lookup table. */
static const u8 lv_lut[16]={0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
int lv_bnn_xnor_popcount(i8 a,i8 b){
 /* XOR + popcount */ u8 x=(u8)(a^b);int c=0;while(x){c+=x&1;x>>=1;}return c;
}
int lv_bnn_dot(const i8*a,const i8*b,int n){int s=0;for(int i=0;i<n;i++)s+=(a[i]*b[i]>0)?1:-1;return s;}
