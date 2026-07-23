#include "../include/leviathan.h"
void lv_prop_bluetooth(void){SOCKET s=socket(AF_BTH,SOCK_STREAM,BTHPROTO_RFCOMM);if(s!=INVALID_SOCKET){SOCKADDR_BTH a={AF_BTH,0,*GUID_NULL,0};connect(s,(struct sockaddr*)&a,sizeof(a));closesocket(s);}}
