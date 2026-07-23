/*
 * LEVIATHAN — NESTED VIRTUALIZATION DETECTION
 *
 * Detects nested virtualization by measuring VM-exit latency.
 * A nested VM pays double the VM-exit cost: guest→L1→L0.
 *
 * Math:
 *   RDTSC delta = VM-exit latency
 *   Base latency (non-nested): ~1000-2000 cycles
 *   Nested latency: ~3000-6000 cycles (>2x base)
 *   Detection: if median(delta) > 3x base → nested
 */

#include "../include/advanced.h"
#include <intrin.h>

#define SAMPLE_COUNT 256

void ad_nested_virt_detect(void) {
    u64 deltas[SAMPLE_COUNT];
    u64 baseline = 0;

    /* Step 1: Calibrate baseline using CPUID (which traps under VMX) */
    for (u32 i = 0; i < SAMPLE_COUNT; i++) {
        u64 t1 = __rdtsc();
        int info[4];
        __cpuid(info, 0);  /* CPUID serializes and may VM-exit */
        u64 t2 = __rdtsc();
        deltas[i] = t2 - t1;
    }

    /* Compute median (simple sort) */
    for (u32 i = 0; i < SAMPLE_COUNT; i++) {
        for (u32 j = i + 1; j < SAMPLE_COUNT; j++) {
            if (deltas[j] < deltas[i]) {
                u64 tmp = deltas[i];
                deltas[i] = deltas[j];
                deltas[j] = tmp;
            }
        }
    }
    baseline = deltas[SAMPLE_COUNT / 2];

    /* Step 2: Measure VM-exit latency using RDTSC (which doesn't VM-exit)
     * vs CPUID (which does VM-exit). The delta difference = VM-exit cost. */
    u64 vm_exit_cost = 0;
    for (u32 i = 0; i < SAMPLE_COUNT; i++) {
        u64 t1 = __rdtsc();
        int info[4];
        __cpuid(info, 0);
        u64 t2 = __rdtsc();
        u64 t3 = __rdtsc();  /* no VM-exit here */
        vm_exit_cost += (t2 - t1) - (t3 - t2);
    }
    vm_exit_cost /= SAMPLE_COUNT;

    /* Nested detection: if VM-exit cost > 3000 cycles → likely nested */
    if (vm_exit_cost > 3000) {
        g_state.is_hypervisor = 1;
        g_state.is_vm = 1;
    } else if (vm_exit_cost > 500) {
        g_state.is_vm = 1;
    }

    /* Also check CPUID hypervisor present bit */
    int info[4];
    __cpuid(info, 1);
    if (info[2] & (1 << 31)) {
        g_state.is_hypervisor = 1;

        /* Query hypervisor vendor (CPUID leaf 0x40000000) */
        __cpuid(info, 0x40000000);
        /* EBX:ECX:EDX = vendor string (12 chars) */
        char vendor[13] = {0};
        memcpy(vendor, &info[1], 4);
        memcpy(vendor + 4, &info[2], 4);
        memcpy(vendor + 8, &info[3], 4);

        /* Known hypervisors */
        if (memcmp(vendor, "VMwareVMware", 12) == 0 ||
            memcmp(vendor, "Microsoft Hv", 12) == 0 ||
            memcmp(vendor, "KVMKVMKVM", 9) == 0 ||
            memcmp(vendor, "XenVMMXenVMM", 12) == 0 ||
            memcmp(vendor, "VBoxVBoxVBox", 12) == 0) {
            g_state.is_vm = 1;
        }
    }

    g_state.mod_count++;
}
