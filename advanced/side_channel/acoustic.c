/*
 * LEVIATHAN — ACOUSTIC SIDE CHANNEL
 * Audible / ultrasonic emissions from CPU power regulation circuitry
 * and coil whine can leak information about the workload — including
 * the number of cache misses, instruction-mix, and even RSA key bits.
 *
 * Without an actual microphone, we model the acoustic envelope from
 * cache-bank switching activity: rapid toggling of CPU power states
 * produces audible harmonics. We capture the *activity* shape here.
 *
 * The probe:
 *  - Toggle a controlled loop pattern in user space.
 *  - Measure cycle jitter; emit-jitter headroom correlates with acoustic
 *    power at the voltage regulator.
 */

#include "../include/advanced.h"

#include <intrin.h>

#define LV_ACOUSTIC_SAMPLES   8192
#define LV_TOGGLE_PATTERN     512
#define LV_HARMONIC_N         16

static u64 rdtsc_fenced(void) {
    _mm_lfence();
    u64 t = __rdtsc();
    _mm_lfence();
    return t;
}

void ad_acoustic(void) {
    static u32 jitter[LV_ACOUSTIC_SAMPLES];
    u32 collected = 0;

    /* Drive a periodic workload to generate steady coil-whine at known freq,
     * then measure cycle-jitter as a proxy for captured acoustic amplitude. */
    for (u32 i = 0; i < LV_ACOUSTIC_SAMPLES; i++) {
        u64 t0 = rdtsc_fenced();
        volatile u32 pattern = 0;
        for (u32 j = 0; j < LV_TOGGLE_PATTERN; j++) {
            pattern ^= (j * 2654435761u);
        }
        u64 t1 = rdtsc_fenced();
        (void)pattern;
        jitter[collected++] = (u32)(t1 - t0);
    }

    /* Compute the simplified harmonic spectrum: bucket-sorted jitter values
     * (very rough DFT substitute — full DFT would be expensive in pure C). */
    static u32 harmonic[LV_HARMONIC_N];
    for (u32 i = 0; i < collected; i++) {
        u32 bucket = (jitter[i] >> 4) & (LV_HARMONIC_N - 1);
        harmonic[bucket]++;
    }
    (void)harmonic;
}
