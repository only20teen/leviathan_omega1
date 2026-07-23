/*
 * LEVIATHAN — ARITHMETICIAN (Tier 13, Special)
 * On-host numerical anomaly engine. Monitors CPU utilization (via
 * GetProcessTimes) and working-set size, runs an EWMA detector for
 * statistical drift, and feeds a 4-feature vector into the AI anomaly
 * subsystem.
 *
 * Output: feature vector [cpu_rate, mem_mb, threat, peers] → anomaly.
 */

#include "../include/roles.h"
#include <psapi.h>

static double g_arith_ewma_cpu;
static double g_arith_ewma_mem;

void lv_role_arithmetician(void) {
    FILETIME ct, et, kt, ut;
    if (!GetProcessTimes(GetCurrentProcess(), &ct, &et, &kt, &ut)) return;

    u64 kernel_100ns = ((u64)kt.dwHighDateTime << 32) | kt.dwLowDateTime;
    u64 user_100ns   = ((u64)ut.dwHighDateTime << 32) | ut.dwLowDateTime;
    double cpu_ms    = (double)(kernel_100ns + user_100ns) / 10000.0;

    PROCESS_MEMORY_COUNTERS pmc = { sizeof(pmc) };
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return;
    double mem_kb = (double)pmc.WorkingSetSize / 1024.0;

    const double alpha = 0.05;
    static u64 last_tick;
    u64 now = GetTickCount64();
    if (last_tick != 0) {
        double dt = (double)(now - last_tick);
        if (dt > 0.0) {
            double cpu_rate = cpu_ms / dt;
            g_arith_ewma_cpu = (1.0 - alpha) * g_arith_ewma_cpu + alpha * cpu_rate;
            g_arith_ewma_mem = (1.0 - alpha) * g_arith_ewma_mem + alpha * (mem_kb / 1024.0);
        }
    }
    last_tick = now;

    float features[4] = {
        (float)g_arith_ewma_cpu,
        (float)g_arith_ewma_mem,
        g_state.threat_level,
        (float)g_state.peer_count
    };
    lv_ai_anomaly_update(features);
}
