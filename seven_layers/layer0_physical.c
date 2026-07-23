/*
 * LAYER 0: PHYSICAL — Hardware/resource abstraction
 *
 * Discovers CPU, memory, network, sensors.
 * Maps the physical world into a resource vector.
 * Math: resource allocation theory, Shannon capacity
 *   R = (cpu, mem, net, disk, ...) in R^n
 *   Constraints: R_i <= C_i
 *   Channel capacity: C = B * log2(1 + SNR)
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer0_physical_init(void) {
    Layer0State *s = &g_cog.physical;
    memset(s, 0, sizeof(*s));

    /* Discover CPU */
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    s->cpu_cores = si.dwNumberOfProcessors;

    /* Discover memory */
    MEMORYSTATUSEX ms = { .dwLength = sizeof(ms) };
    GlobalMemoryStatusEx(&ms);
    s->mem_total = ms.ullTotalPhys;
    s->mem_available = ms.ullAvailPhys;
    s->mem_pressure = 1.0f - (float)(s->mem_available) / (float)(s->mem_total);

    /* Discover network interfaces */
    s->net_interfaces = 0;
    PMIB_IPADDRTABLE addrTable = NULL;
    ULONG size = 0;
    if (GetIpAddrTable(NULL, &size, 0) == ERROR_INSUFFICIENT_BUFFER) {
        addrTable = (PMIB_IPADDRTABLE)HeapAlloc(GetProcessHeap(), 0, size);
        if (addrTable && GetIpAddrTable(addrTable, &size, 0) == NO_ERROR) {
            s->net_interfaces = addrTable->dwNumEntries;
        }
        if (addrTable) HeapFree(GetProcessHeap(), 0, addrTable);
    }

    s->boot_timestamp = GetTickCount64();
    s->cpu_load = 0.0f;
    s->thermal_state = 0.0f;
    s->net_bandwidth = 0.0f;

    /* Initialize resource vector (normalized 0..1) */
    s->resource_vector[0] = (float)s->cpu_cores / 64.0f;  /* normalized CPU */
    s->resource_vector[1] = (float)(s->mem_total) / (float)(64ULL * 1024 * 1024 * 1024);  /* normalized mem */
    s->resource_vector[2] = (float)s->net_interfaces / 8.0f;  /* normalized net */
    s->resource_vector[3] = 0.5f;  /* disk (placeholder) */
    for (int i = 4; i < 8; i++) s->resource_vector[i] = 0.0f;
}

void layer0_physical_process(void) {
    Layer0State *s = &g_cog.physical;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_PHYSICAL + 1)], &msg)) {
        switch (msg.type) {
            case MSG_TICK: {
                /* Refresh CPU load */
                static u64 prev_idle = 0, prev_total = 0;

                FILETIME idle, kernel, user;
                if (GetSystemTimes(&idle, &kernel, &user)) {
                    u64 idle_t = ((u64)idle.dwHighDateTime << 32) | idle.dwLowDateTime;
                    u64 kern_t = ((u64)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime;
                    u64 user_t = ((u64)user.dwHighDateTime << 32) | user.dwLowDateTime;
                    u64 total_t = kern_t + user_t;

                    if (prev_total > 0) {
                        u64 total_delta = total_t - prev_total;
                        u64 idle_delta = idle_t - prev_idle;
                        if (total_delta > 0) {
                            s->cpu_load = 1.0f - (float)((double)idle_delta / (double)total_delta);
                        }
                    }
                    prev_idle = idle_t;
                    prev_total = total_t;
                }

                /* Refresh memory */
                MEMORYSTATUSEX ms = { .dwLength = sizeof(ms) };
                GlobalMemoryStatusEx(&ms);
                s->mem_available = ms.ullAvailPhys;
                s->mem_pressure = 1.0f - (float)(s->mem_available) / (float)(s->mem_total);

                /* Update resource vector */
                s->resource_vector[0] = s->cpu_load;
                s->resource_vector[1] = s->mem_pressure;
                s->resource_vector[2] = (float)s->net_interfaces / 8.0f;

                /* Thermal heuristic: high CPU + high mem = hot */
                s->thermal_state = (s->cpu_load * 0.6f + s->mem_pressure * 0.4f);
                if (s->thermal_state > 1.0f) s->thermal_state = 1.0f;

                /* Send resource snapshot upward */
                layer_send_up(LAYER_PHYSICAL, MSG_TICK,
                              (const u8*)s->resource_vector,
                              sizeof(s->resource_vector), PRIO_NORMAL);

                /* If thermal critical, alert */
                if (s->thermal_state > 0.85f) {
                    u8 alert = (u8)(s->thermal_state * 255);
                    layer_send_up(LAYER_PHYSICAL, MSG_THREAT_DETECTED,
                                  &alert, 1, PRIO_HIGH);
                }
                break;
            }

            case MSG_THREAT_DETECTED: {
                /* Pass threat upward with resource context */
                u8 context[9];
                context[0] = (u8)(s->cpu_load * 255);
                context[1] = (u8)(s->mem_pressure * 255);
                context[2] = (u8)(s->thermal_state * 255);
                context[3] = (u8)(s->cpu_cores);
                memcpy(context + 4, &s->mem_available, 4);
                context[8] = (u8)s->net_interfaces;
                layer_send_up(LAYER_PHYSICAL, MSG_THREAT_DETECTED,
                              context, sizeof(context), PRIO_CRITICAL);
                break;
            }

            default: break;
        }
    }
}
