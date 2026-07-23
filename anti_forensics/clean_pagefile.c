#include "../include/leviathan.h"
void af_clean_pagefile(void){HKEY hk;if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management",0,KEY_SET_VALUE,&hk)==0){DWORD v=1;RegSetValueExA(hk,"ClearPageFileAtShutdown",0,REG_DWORD,(u8*)&v,sizeof(v));RegCloseKey(hk);}}
