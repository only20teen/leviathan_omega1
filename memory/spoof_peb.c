#include "../include/leviathan.h"
void mf_spoof_peb(void){u8*peb=(u8*)__readgsqword(0x60);if(!peb)return;DWORD old;VirtualProtect(peb,0x1000,PAGE_READWRITE,&old);peb[2]=0;*(u32*)(peb+0xBC)=0;*(u32*)(peb+0xC0)=0;*(u32*)(peb+0xC4)=0;for(int i=0;i<16;i++)peb[0x10+i]=0;*(u64*)(peb+0x20)=0;VirtualProtect(peb,0x1000,old,&old);}
