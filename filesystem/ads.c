#include "../include/leviathan.h"
int fs_ads_write(const wchar_t*fp,const wchar_t*sn,u8*d,u32 s){wchar_t full[MAX_PATH];swprintf(full,MAX_PATH,L"%s:%s",fp,sn);HANDLE h=CreateFileW(full,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return 0;DWORD w;WriteFile(h,d,s,&w,0);CloseHandle(h);return w==s;}
