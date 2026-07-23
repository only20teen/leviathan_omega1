#include "../include/leviathan.h"
/* winograd.c — Winograd convolution F(2x2, 3x3).
 * Reduces 3x3 conv to 2x2 output via Winograd minimal filter algorithm.
 * ~2.25x fewer multiplies than im2col. */
static const float lv_win_G[16]={1,0,0.5f,0,0.5f,1,1,1,0,0,0,1,1,0,-1,1};
static const float lv_win_AT[12]={1,1,1,0,0,1,-1,2,2,-1,1,0,-1,0,0,1,0,-1};
static const float lv_win_BT[16]={1,0.5f,0,0,0.5f,1,0,-1,1,1,1,0,0,0,0,1};
void lv_winograd_f23(const float*tile,const float*w,float*out){
 /* tile: 4x4 input, w: 3x3, out: 2x2 */ float U[16],V[9],M[16];
 /* transform weights: U = G w G^T */ float gw[9];for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<3;k++)for(int l=0;l<3;l++)s+=lv_win_G[i*4+k]*w[k*3+l]*lv_win_G[j*4+l];gw[i*4+j]=s;}
 /* transform input: V = B^T d B */ for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<4;k++)for(int l=0;l<4;l++)s+=lv_win_BT[k*4+i]*tile[k*4+l]*lv_win_BT[l*4+j];V[i*4+j]=s;}
 /* M = U ⊙ V */ for(int i=0;i<4;i++)for(int j=0;j<4;j++)M[i*4+j]=gw[i*4+j]*V[i*4+j];
 /* inverse transform: Y = A^T M A */ for(int i=0;i<2;i++)for(int j=0;j<2;j++){float s=0;
  for(int k=0;k<4;k++)for(int l=0;l<4;l++)s+=lv_win_AT[i*4+k]*M[k*4+l]*lv_win_AT[j*4+l];out[i*2+j]=s;}
}
