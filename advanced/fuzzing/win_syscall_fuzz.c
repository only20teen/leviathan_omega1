/*
 * LEVIATHAN — WINDOWS NT* SYSCALL FUZZER
 *
 * Fuzzes Windows native syscalls (Nt* functions) with
 * pseudo-random arguments. Uses SEH to catch crashes.
 *
 * Math:
 *   Syscall index: each Nt* has a syscall number 0..0x1FF
 *   Argument generation: each of 6 args is random u64
 *   Bias: 40% NULL, 20% small int, 20% pointer, 20% random u64
 *   Crash detection: __try/__except catches ACCESS_VIOLATION
 */

#include "../include/advanced.h"
#include <intrin.h>

#define FUZZ_ROUNDS 32768

typedef NTSTATUS (NTAPI *NtSyscallFunc)(void);

static u64 gen_fuzz_arg(u32 seed) {
    seed = seed * 1103515245u + 12345u;
    u32 type = seed % 10;

    if (type < 4) return 0;                          /* NULL */
    if (type < 6) return (u64)(seed % 0x100);        /* small int */
    if (type < 8) return (u64)0x10000000 + (seed << 4); /* "pointer" */
    return ((u64)seed << 32) | seed;                 /* random */
}

void ad_win_syscall_fuzz(void) {
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    if (!ntdll) return;

    /* List of interesting Nt* syscalls to fuzz */
    const char *syscall_names[] = {
        "NtCreateFile", "NtOpenFile", "NtReadFile", "NtWriteFile",
        "NtCreateProcess", "NtOpenProcess", "NtAllocateVirtualMemory",
        "NtFreeVirtualMemory", "NtMapViewOfSection", "NtUnmapViewOfSection",
        "NtCreateSection", "NtOpenSection", "NtCreateThread", "NtSuspendThread",
        "NtSetInformationProcess", "NtQueryInformationProcess",
        "NtSetInformationThread", "NtLoadDriver", "NtUnloadDriver",
        "NtCreateKey", "NtOpenKey", "NtSetValueKey", "NtDeleteKey",
        "NtDeviceIoControlFile", "NtFsControlFile", "NtCreateEvent",
        "NtSetEvent", "NtCreateMutant", "NtCreateSemaphore"
    };
    u32 syscall_count = sizeof(syscall_names) / sizeof(syscall_names[0]);

    u32 seed = (u32)GetTickCount64();

    for (u32 round = 0; round < FUZZ_ROUNDS; round++) {
        /* Pick a random syscall */
        seed = seed * 1103515245u + 12345u;
        u32 idx = seed % syscall_count;

        NtSyscallFunc func = (NtSyscallFunc)GetProcAddress(ntdll, syscall_names[idx]);
        if (!func) continue;

        /* Generate 6 random arguments */
        u64 args[6];
        for (int a = 0; a < 6; a++) {
            seed = seed * 1103515245u + 12345u;
            args[a] = gen_fuzz_arg(seed);
        }

        /* Call with SEH crash protection */
        __try {
            func((void*)args[0], (void*)args[1], (void*)args[2],
                 (void*)args[3], (void*)args[4], (void*)args[5]);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            /* Crash caught — log and continue */
            g_state.mod_count++;
        }
    }

    g_state.mod_count++;
}
