#include "../include/leviathan.h"
void lv_pe_spoof(void){void*b=GetModuleHandleA(0);IMAGE_DOS_HEADER*d=(IMAGE_DOS_HEADER*)b;IMAGE_NT_HEADERS*n=(IMAGE_NT_HEADERS*)((u8*)b+d->e_lfanew);DWORD o;VirtualProtect(&n->FileHeader.TimeDateStamp,4,2,&o);n->FileHeader.TimeDateStamp=0x5B12D900;VirtualProtect(&n->FileHeader.TimeDateStamp,4,o,&o);}
