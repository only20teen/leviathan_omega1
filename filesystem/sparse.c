#include "../include/leviathan.h"
void fs_create_sparse(const char*p){HANDLE h=CreateFileA(p,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_SPARSE_FILE,0);if(h!=INVALID_HANDLE_VALUE){DWORD w;DeviceIoControl(h,FSCTL_SET_SPARSE,0,0,0,0,&w,0);SetFilePointer(h,0x100000,0,FILE_BEGIN);SetEndOfFile(h);CloseHandle(h);}}
