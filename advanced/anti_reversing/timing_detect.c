/*
 * LEVIATHAN — TIMING-BASED DEBUGGER DETECTION (ANTI-REVERSING)
 * A debugger single-stepping the binary stretches a known constant-time
 * workload by orders of magnitude. We run a calibration loop, compute the
 * median wall-clock time for one iteration, then re-run it periodically: a
 * debugger-driven environment inflates that median by >10x in practice.
 *
 * Also catches Valgrind / DBI frameworks (Pin, Frida) — they all add
 * per-instruction overhead.
 */

#include "../include/advanced.h>
#include <intrin.h>

#define LV_TIME_SAMPLES  64
#define LV_TIME_ITER     4096

static u64 rdtsc_fenced(void) {
    _mm_lfence();
    u64 t = __rdtsc();
    _mm_lfence();
    return t;
}

static int cmp_u64(const void *a, const void *b) {
    u64 x = *(const u64 *)a, y = *(const u64 *)b;
    return (x > y) - (x < y);
}

static u64 median(u64 *arr, u32 n) {
    /* Bubble sort for tiny arrays — keep deps out. */
    for (u32 i = 0; i < n; i++) {
        for (u32 j = i + 1; j < n; j++) {
            if (arr[j] < arr[i]) { u64 t = arr[i]; arr[i] = arr[j]; arr[j] = t; }
        }
    }
    return arr[n / 2];
}

static u64 calibrate(void) {
    static u64 samples[LV_TIME_SAMPLES];
    for (u32 i = 0; i < LV_TIME_SAMPLES; i++) {
        u64 t0 = rdtsc_fenced();
        volatile u64 acc = 0;
        for (u32 j = 0; j < LV_TIME_ITER; j++) acc += (j * 0x9E3779B97F4A7C15ULL);
        u64 t1 = rdtsc_fenced();
        (void)acc;
        samples[i] = t1 - t0;
    }
    return median(samples, LV_TIME_SAMPLES);
}

void ad_timing_detect(void) {
    static u64 baseline = 0;
    if (!baseline) {
        baseline = calibrate();
        return;
    }

    /* Re-run the calibration. If we are >4x the baseline, assume instrumentation. */
    u64 now = calibrate();
    if (now > baseline * 4) {
        g_state.is_debugged = 1;
        g_state.threat_level = 0.9f;
        g_state.mode = MODE_STEALTH;
    } else if (now > baseline * 2) {
        g_state.threat_level = 0.5f;
        g_state.mode = MODE_STEALTH;
    }
}
