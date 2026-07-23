#include "../include/leviathan.h"
/* init.c — weight initialization routines.
 * He (Kaiming) for ReLU nets, Glorot/Xavier for tanh/sigmoid, Lecun, Orthogonal. */
void lv_init_he(float*W,int n,int fan_in){float s=sqrtf(2.0f/fan_in);for(int i=0;i<n;i++)W[i]=s*(((float)rand()/RAND_MAX)*2.0f-1.0f);}
void lv_init_glorot(float*W,int n,int fan_in,int fan_out){float s=sqrtf(6.0f/(fan_in+fan_out));for(int i=0;i<n;i++)W[i]=s*(((float)rand()/RAND_MAX)*2.0f-1.0f);}
void lv_init_lecun(float*W,int n,int fan_in){float s=sqrtf(1.0f/fan_in);for(int i=0;i<n;i++)W[i]=s*(((float)rand()/RAND_MAX)*2.0f-1.0f);}
void lv_init_orthogonal(float*W,int rows,int cols){
 for(int i=0;i<rows*cols;i++)W[i]=((float)rand()/RAND_MAX)*2.0f-1.0f;
 /* QR via Gram-Schmidt over rows */
 for(int r=0;r<rows;r++){
  for(int i=0;i<r;i++){float dot=0;for(int c=0;c<cols;c++)dot+=W[r*cols+c]*W[i*cols+c];
   for(int c=0;c<cols;c++)W[r*cols+c]-=dot*W[i*cols+c];}
  float n=0;for(int c=0;c<cols;c++)n+=W[r*cols+c]*W[r*cols+c];n=sqrtf(n);
  if(n>1e-9f)for(int c=0;c<cols;c++)W[r*cols+c]/=n;
 }
}
