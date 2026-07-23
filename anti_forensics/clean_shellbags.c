#include "../include/leviathan.h"
void af_clean_shellbags(void){RegDeleteKeyA(HKEY_CURRENT_USER,"Software\\Microsoft\\Windows\\Shell\\Bags");RegDeleteKeyA(HKEY_CURRENT_USER,"Software\\Microsoft\\Windows\\Shell\\BagMRU");}
