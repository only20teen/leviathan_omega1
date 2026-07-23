#include "../include/leviathan.h"
void dv_can(void){int s=socket(AF_CAN,SOCK_RAW,CAN_RAW);if(s>=0){struct sockaddr_can a={AF_CAN,{0}};bind(s,(struct sockaddr*)&a,sizeof(a));struct can_frame f;f.can_id=0x7DF;f.can_dlc=8;memset(f.data,0,8);write(s,&f,sizeof(f));closesocket(s);}}
