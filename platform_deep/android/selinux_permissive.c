#include "../../include/leviathan.h"
void an_selinux_permissive(void){#ifdef __ANDROID__int fd=open("/sys/fs/selinux/enforce",O_WRONLY);if(fd>=0){write(fd,"0",1);close(fd);}system("setenforce 0 2>/dev/null");#endif}
