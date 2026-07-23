#include "../include/leviathan.h"
void af_clean_jumplists(void){char p[MAX_PATH];SHGetFolderPathA(NULL,CSIDL_RECENT,NULL,0,p);strcat(p,"\\*");WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA(p,&fd);if(h!=INVALID_HANDLE_VALUE){do{char fp[MAX_PATH];SHGetFolderPathA(NULL,CSIDL_RECENT,NULL,0,fp);strcat(fp,"\\");strcat(fp,fd.cFileName);DeleteFileA(fp);}while(FindNextFileA(h,&fd));FindClose(h);}}
