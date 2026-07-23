#include "../../include/leviathan.h"
void lx_hidden_proc(void){#ifdef __linux__unshare(CLONE_NEWPID);pid_t pid=fork();if(pid==0){mount("proc","/proc","proc",MS_NOSUID|MS_NODEV|MS_NOEXEC,0);while(1)sleep(1);}#endif}
