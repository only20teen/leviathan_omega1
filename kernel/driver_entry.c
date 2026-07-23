#include "../include/leviathan.h"
NTSTATUS DriverEntry(PDRIVER_OBJECT d,PUNICODE_STRING r){d->DriverUnload=rk_driver_unload;rk_install();return STATUS_SUCCESS;}
VOID rk_driver_unload(PDRIVER_OBJECT d){if(g_rk_filter.Filter)FltUnregisterFilter(g_rk_filter.Filter);}
