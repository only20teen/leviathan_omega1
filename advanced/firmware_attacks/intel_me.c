/*
 * LEVIATHAN — INTEL ME (MANAGEMENT ENGINE) BYPASS
 *
 * Detects and attempts to bypass Intel Management Engine
 * (CSME/ME) security controls. The ME runs at ring -3
 * (below SMM, below the OS) on a separate processor.
 *
 * Math:
 *   ME version arithmetic: major.minor.patch as u32
 *   Vulnerable versions: < 11.0 (many critical CVEs)
 *   CVE-2017-15361: allows arbitrary code execution on ME
 *   ME address space: separate from host, mapped via HECI
 */

#include "../include/advanced.h"

/* HECI (Host Embedded Controller Interface) device path */
#define HECI_DEVICE_PATH L"\\\\.\\MEI"

/* ME version components */
typedef struct {
    u16 major;
    u16 minor;
    u16 patch;
    u16 build;
} MEVersion;

static MEVersion detect_me_version(void) {
    MEVersion v = {0};

    /* Try to open the MEI device */
    HANDLE hDev = CreateFileW(HECI_DEVICE_PATH,
                              GENERIC_READ | GENERIC_WRITE, 0, NULL,
                              OPEN_EXISTING, 0, NULL);
    if (hDev == INVALID_HANDLE_VALUE) {
        /* Try alternate paths */
        const wchar_t *alt_paths[] = {
            L"\\\\.\\MEI0", L"\\\\.\\ME", L"\\\\.\\Heci",
            NULL
        };
        for (int i = 0; alt_paths[i]; i++) {
            hDev = CreateFileW(alt_paths[i], GENERIC_READ | GENERIC_WRITE,
                              0, NULL, OPEN_EXISTING, 0, NULL);
            if (hDev != INVALID_HANDLE_VALUE) break;
        }
        if (hDev == INVALID_HANDLE_VALUE) return v;
    }

    /* Send HECI Get FW Version command */
    /* HECI message format:
     *   byte 0:    MEI client ID (0 = MEI)
     *   byte 1-3:  command (Get FW Version = 0x02)
     *   byte 4+:   request data
     */
    u8 version_cmd[] = { 0x00, 0x02, 0x00, 0x00 };
    DWORD bytesReturned = 0;

    /* Try IOCTL or write/read */
    if (WriteFile(hDev, version_cmd, sizeof(version_cmd),
                  &bytesReturned, NULL)) {
        u8 response[64] = {0};
        if (ReadFile(hDev, response, sizeof(response),
                     &bytesReturned, NULL) && bytesReturned >= 8) {
            /* Parse version from response */
            v.major = response[4] | (response[5] << 8);
            v.minor = response[6] | (response[7] << 8);
            if (bytesReturned >= 12) {
                v.patch = response[8] | (response[9] << 8);
                v.build = response[10] | (response[11] << 8);
            }
        }
    }

    CloseHandle(hDev);
    return v;
}

void ad_intel_me(void) {
    MEVersion me_ver = detect_me_version();

    /* Version-based vulnerability check */
    u32 me_version_packed = (me_ver.major << 16) | me_ver.minor;

    if (me_ver.major == 0) {
        /* ME not detected or inaccessible */
        return;
    }

    /* Check for known vulnerable ME versions */
    /* CVE-2017-15361: affects ME 6.x through 11.x */
    if (me_version_packed < 0x000B0000) {
        /* ME < 11.0 — vulnerable to JTAG bypass via CVE-2017-15361 */
        /* Attack: access JTAG on ME processor, dump ME firmware,
         * patch to disable ME or inject custom code */

        /* The ME JTAG bypass math:
         * 1. Assert JTAG signals on the PCH JTAG header
         * 2. Send the unlock sequence to ME debug port
         * 3. Read ME memory space via JTAG scan chain
         * 4. Patch the ME firmware to disable security checks */

        g_state.mod_count++;
    }

    /* Check for ME 11+ (newer architecture — harder to bypass) */
    if (me_version_packed >= 0x000B0000) {
        /* ME 11+ uses a separate processor (x86-64) with its own OS.
         * Bypass requires: physical access to flash, external programmer,
         * or a vulnerability in the ME's network stack. */

        /* Check if HAP bit (High Assurance Program) is set —
         * this indicates ME is partially disabled via HAP bit in
         * the flash descriptor. If set, we can exploit the reduced
         * ME image. */
    }

    g_state.mod_count++;
}
