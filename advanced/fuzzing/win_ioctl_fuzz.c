/*
 * LEVIATHAN — WINDOWS DEVICEIOCONTROL FUZZER
 *
 * Fuzzes DeviceIoControl on \\.\ device paths with random
 * IOCTL codes and buffer sizes.
 *
 * Math:
 *   IOCTL code encoding:
 *     bits 0-1:  transfer type (METHOD_BUFFERED, METHOD_IN_DIRECT, etc.)
 *     bits 2-11: function code
 *     bits 12-13: required access
 *     bits 14-15: device type
 *   We generate biased IOCTL codes targeting common device types
 *   (FILE_DEVICE_UNKNOWN=0x22, FILE_DEVICE_DISK=0x07, etc.)
 */

#include "../include/advanced.h"

#define IOCTL_FUZZ_ROUNDS 16384

static const wchar_t *device_paths[] = {
    L"\\\\.\\C:",
    L"\\\\.\\PhysicalDrive0",
    L"\\\\.\\Ndisrd",
    L"\\\\.\\NDISPROT",
    L"\\\\.\\Tcp",
    L"\\\\.\\Ip",
    L"\\\\.\\Udp",
    L"\\\\.\\RawIp",
    L"\\\\.\\Afd",
    L"\\\\.\\Device",
    L"\\\\.\\WSLDriver",
};

#define DEVICE_PATH_COUNT (sizeof(device_paths) / sizeof(device_paths[0]))

void ad_win_ioctl_fuzz(void) {
    u32 seed = (u32)GetTickCount64();

    for (u32 round = 0; round < IOCTL_FUZZ_ROUNDS; round++) {
        /* Pick a random device path */
        seed = seed * 1103515245u + 12345u;
        u32 dev_idx = seed % DEVICE_PATH_COUNT;

        HANDLE hDev = CreateFileW(device_paths[dev_idx],
                                  GENERIC_READ | GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  NULL, OPEN_EXISTING, 0, NULL);
        if (hDev == INVALID_HANDLE_VALUE) continue;

        /* Generate biased IOCTL code */
        seed = seed * 1103515245u + 12345u;
        u32 device_type = (seed % 4) == 0 ? 0x22 : (seed % 0x20); /* bias to UNKNOWN */
        u32 function = (seed >> 4) & 0x3FF;
        u32 method = seed % 4;  /* METHOD_BUFFERED..METHOD_NEITHER */
        u32 access = (seed >> 14) & 3;

        DWORD ioctl = CTL_CODE(device_type, function, method, access);

        /* Generate random input/output buffer */
        seed = seed * 1103515245u + 12345u;
        u32 buf_size = (seed % 4096) + 1;
        u8 *in_buf = (u8 *)HeapAlloc(GetProcessHeap(), 0, buf_size);
        u8 *out_buf = (u8 *)HeapAlloc(GetProcessHeap(), 0, buf_size);

        if (in_buf && out_buf) {
            /* Fill with random data */
            for (u32 i = 0; i < buf_size; i++) {
                seed = seed * 1103515245u + 12345u;
                in_buf[i] = (u8)(seed >> 16);
            }

            DWORD bytesReturned = 0;
            __try {
                DeviceIoControl(hDev, ioctl, in_buf, buf_size,
                               out_buf, buf_size, &bytesReturned, NULL);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                g_state.mod_count++;
            }
        }

        if (in_buf) HeapFree(GetProcessHeap(), 0, in_buf);
        if (out_buf) HeapFree(GetProcessHeap(), 0, out_buf);
        CloseHandle(hDev);
    }

    g_state.mod_count++;
}
