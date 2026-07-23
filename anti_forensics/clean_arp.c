#include "../include/leviathan.h"
void af_clean_arp(void){typedef DWORD(WINAPI*DA)(void);HMODULE d=LoadLibraryA("iphlpapi.dll");if(d){DA f=(DA)GetProcAddress(d,"DeleteArpCache");if(f)f();FreeLibrary(d);}}
