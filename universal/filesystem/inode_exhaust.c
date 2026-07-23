#include "../../include/leviathan.h"
void fs_inode_exhaust(void){char path[256];for(int i=0;i<10000000;i++){snprintf(path,256,"/tmp/lv_%d",i);int fd=creat(path,0644);if(fd>=0)close(fd);else break;}}
