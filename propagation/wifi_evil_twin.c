#include "../include/leviathan.h"
void lv_prop_wifi(void){HMODULE w=LoadLibraryA("wlanapi.dll");if(!w)return;typedef DWORD(WINAPI*WlanOpenHandle_t)(DWORD,PVOID,PDWORD,PHANDLE);WlanOpenHandle_t f=(WlanOpenHandle_t)GetProcAddress(w,"WlanOpenHandle");if(f){HANDLE h;DWORD v;f(2,0,&v,&h);}FreeLibrary(w);}
