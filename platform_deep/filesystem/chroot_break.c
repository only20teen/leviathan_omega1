#include "../../include/leviathan.h"
void fs_chroot_break(void){#ifdef __linux__mkdir("/tmp/jail",0755);chroot("/tmp/jail");int fd=open(".",O_RDONLY);chdir("../../../../..");chroot(".");fchdir(fd);close(fd);#endif}
