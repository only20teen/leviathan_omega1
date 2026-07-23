#include "../include/leviathan.h"
void af_clean_dns(void){typedef BOOL(WINAPI*DF)(void);HMODULE d=LoadLibraryA("dnsapi.dll");if(d){DF f=(DF)GetProcAddress(d,"DnsFlushResolverCache");if(f)f();FreeLibrary(d);}}
