#include "../include/leviathan.h"
/* dct.c — DCT-II for image patches. Used by compression & steganography. */
void lv_dct2d_8x8(const float*in,float*out){
 /* 1D DCT along rows then columns */ static const float c[8]={0.7071f,0.7071f,0.7071f,0.7071f,0.7071f,0.7071f,0.7071f,0.7071f};
 float tmp[64];
 for(int y=0;y<8;y++)for(int u=0;u<8;u++){float s=0;for(int x=0;x<8;x++)s+=in[y*8+x]*cosf((2*x+1)*u*M_PI/16);tmp[y*8+u]=s*sqrtf(2.0f/8)*(u==0?1.0f/sqrtf(2.0f):1.0f);}
 for(int x=0;x<8;x++)for(int v=0;v<8;v++){float s=0;for(int y=0;y<8;y++)s+=tmp[y*8+x]*cosf((2*y+1)*v*M_PI/16);out[v*8+x]=s*sqrtf(2.0f/8)*(v==0?1.0f/sqrtf(2.0f):1.0f);}
}
void lv_idct2d_8x8(const float*in,float*out){
 float tmp[64];
 for(int v=0;v<8;v++)for(int x=0;x<8;x++){float s=0;for(int u=0;u<8;u++){float c=(u==0)?1.0f/sqrtf(2.0f):1.0f;s+=c*in[v*8+u]*cosf((2*x+1)*u*M_PI/16);}tmp[v*8+x]=s*sqrtf(2.0f/8);}
 for(int y=0;y<8;y++)for(int x=0;x<8;x++){float s=0;for(int v=0;v<8;v++){float c=(v==0)?1.0f/sqrtf(2.0f):1.0f;s+=c*tmp[v*8+x]*cosf((2*y+1)*v*M_PI/16);}out[y*8+x]=s*sqrtf(2.0f/8);}
}
