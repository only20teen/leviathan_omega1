#include "../include/leviathan.h"
/* cnn.c — minimal LeNet-style CNN forward (inference-only).
 * Layers: conv(5x5x6) → maxpool(2x2) → conv(5x5x16) → maxpool(2x2) → fc(120) → fc(84) → fc(10) */
typedef struct{float*c1,*b1,*c2,*b2,*f1,*bf1,*f2,*bf2,*f3,*bf3;}lenet_params;
void lv_lenet_forward(const lenet_params*p,const float*img,int H,int Wd,float*out10){
 float c1out[(H-4)*(W-4)*6];
 extern void lv_conv2d_forward(const float*,const float*,const float*,float*,int,int,int,int,int);
 extern void lv_maxpool_forward(const float*,float*,int,int,int,int);
 lv_conv2d_forward(p->c1,img,p->b1,c1out,H,Wd,1,6,5);
 int OH=(H-4),OW=(Wd-4);
 float p1out[(OH/2)*(OW/2)*6];lv_maxpool_forward(c1out,p1out,OH,OW,6,2);
 int H2=OH/2,W2=OW/2;
 float c2out[(H2-4)*(W2-4)*16];
 lv_conv2d_forward(p->c2,p1out,p->b2,c2out,H2,W2,6,16,5);
 OH=H2-4;OW=W2-4;
 float p2out[(OH/2)*(OW/2)*16];lv_maxpool_forward(c2out,p2out,OH,OW,16,2);
 /* flatten + FC chain */
 int flat=(OH/2)*(OW/2)*16;
 float h1[120];for(int o=0;o<120;o++){float s=p->bf1[o];for(int i=0;i<flat;i++)s+=p->f1[o*flat+i]*p2out[i];h1[o]=s;}
 for(int o=0;o<120;o++)if(h1[o]<0)h1[o]=0;
 float h2[84];for(int o=0;o<84;o++){float s=p->bf2[o];for(int i=0;i<120;i++)s+=p->f2[o*120+i]*h1[i];h2[o]=s;}
 for(int o=0;o<84;o++)if(h2[o]<0)h2[o]=0;
 for(int o=0;o<10;o++){float s=p->bf3[o];for(int i=0;i<84;i++)s+=p->f3[o*84+i]*h2[i];out10[o]=s;}
}
