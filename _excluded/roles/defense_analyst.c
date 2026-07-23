/*
 * LEVIATHAN — DEFENSE ANALYST (Tier 2, Defense)
 * Pretends to be a blue-team telemetry harvester. Snapshots the
 * running processes (counts EDR-like images) and the TCP table (counts
 * established sessions) and feeds the resulting feature vector into the
 * AI anomaly subsystem.
 *
 * Output: predicts whether we're about to be flagged, and lifts the
 * evade subsystem into "specific EDR" mode when the predicted attack
 * probability exceeds 0.6.
 */

#include "../include/roles.h"
#include <iphlpapi.h>

#pragma comment(lib, "iphlpapi.lib")

static float g_da_last_attack_estimate;

void lv_role_defense_analyst(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    u32 edr_count = 0, proc_count = 0;
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe = { sizeof(pe) };
        if (Process32FirstW(snap, &pe)) {
            do {
                proc_count++;
                const wchar_t *suspect[] = {
                    L"MsMpEng",   L"csfalcon",  L"csfalconservice",
                    L"SentinelAgent", L"SentinelService",
                    L"cb.exe",    L"EKRN",      L"avp",
                    L"bdservicehost", L"vsserv",
                    L"tmlisten",  L"ntrtscan",  L"McAfee",
                    L"masvc",     L"elastic-agent",
                    0
                };
                for (u32 s = 0; suspect[s]; s++) {
                    if (wcsstr(pe.szExeFile, suspect[s])) { edr_count++; break; }
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    }

    MIB_TCPTABLE_OWNER_PID *table = NULL;
    u32 sz = 0, established = 0;
    if (GetExtendedTcpTable(NULL, &sz, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0)
        == ERROR_INSUFFICIENT_BUFFER) {
        table = (MIB_TCPTABLE_OWNER_PID *)HeapAlloc(GetProcessHeap(), 0, sz);
        if (table && GetExtendedTcpTable(table, &sz, FALSE, AF_INET,
                                          TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            for (u32 i = 0; i < table->dwNumEntries; i++) {
                if (table->table[i].dwState == MIB_TCP_STATE_ESTAB) established++;
            }
        }
        if (table) HeapFree(GetProcessHeap(), 0, table);
    }

    float features[4] = {
        (float)edr_count,
        (float)(edr_count * 8) / (proc_count + 1),
        (float)established,
        g_state.threat_level
    };

    lv_ai_anomaly_update(features);
    g_da_last_attack_estimate = lv_ai_anomaly_check(features);

    if (g_da_last_attack_estimate > 0.6f) {
        lv_evade_edr_specific();
    }
}
