/*
 * LEVIATHAN — WINDOWS REGISTRY FUZZER
 *
 * Fuzzes the Windows registry API with random key names,
 * value types, and data sizes. Crashes in win32k.sys
 * configuration routines are captured via SEH.
 *
 * Math:
 *   Key name generation: pseudo-random base36 string of length 4-32
 *   Value types: REG_DWORD, REG_QWORD, REG_SZ, REG_BINARY, REG_MULTI_SZ
 *   Data size: 0..4096
 */

#include "../include/advanced.h"

#define REG_FUZZ_ROUNDS 16384

static const char *reg_roots[] = {
    "SOFTWARE\\Microsoft\\Windows\\CurrentVersion",
    "SYSTEM\\CurrentControlSet\\Services",
    "SYSTEM\\CurrentControlSet\\Control",
    "SOFTWARE\\Classes",
    "SOFTWARE\\Policies",
};

#define REG_ROOT_COUNT (sizeof(reg_roots) / sizeof(reg_roots[0]))

static void gen_random_key(char *out, u32 max_len) {
    static const char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    static u32 seed = 0x4C564247;
    u32 len = (seed % 28) + 4;
    if (len > max_len - 1) len = max_len - 1;

    for (u32 i = 0; i < len; i++) {
        seed = seed * 1103515245u + 12345u;
        out[i] = charset[(seed >> 16) % 36];
    }
    out[len] = 0;
}

void ad_win_registry_fuzz(void) {
    u32 seed = (u32)GetTickCount64();

    for (u32 round = 0; round < REG_FUZZ_ROUNDS; round++) {
        /* Pick root */
        seed = seed * 1103515245u + 12345u;
        const char *root = reg_roots[seed % REG_ROOT_COUNT];

        /* Generate subkey name */
        char subkey[64];
        gen_random_key(subkey, sizeof(subkey));

        /* Build full path */
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s\\%s", root, subkey);

        /* Create or open the key */
        HKEY hKey = NULL;
        DWORD disposition = 0;

        __try {
            if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, full_path, 0, NULL, 0,
                               KEY_SET_VALUE | KEY_QUERY_VALUE,
                               NULL, &hKey, &disposition) == ERROR_SUCCESS) {
                /* Generate random value */
                seed = seed * 1103515245u + 12345u;
                u32 val_type_idx = seed % 5;
                DWORD val_types[] = { REG_DWORD, REG_QWORD, REG_SZ,
                                      REG_BINARY, REG_MULTI_SZ };
                DWORD val_type = val_types[val_type_idx];

                /* Generate random data */
                seed = seed * 1103515245u + 12345u;
                u32 data_size = (seed % 256) + 1;
                u8 data[256];
                for (u32 i = 0; i < data_size; i++) {
                    seed = seed * 1103515245u + 12345u;
                    data[i] = (u8)(seed >> 16);
                }

                /* Set value */
                char val_name[32];
                gen_random_key(val_name, sizeof(val_name));
                RegSetValueExA(hKey, val_name, 0, val_type, data, data_size);

                /* Query value back */
                u8 query_buf[256];
                DWORD query_size = sizeof(query_buf);
                DWORD query_type = 0;
                RegQueryValueExA(hKey, val_name, NULL, &query_type,
                                query_buf, &query_size);

                /* Clean up: delete the value and key */
                RegDeleteValueA(hKey, val_name);
                RegCloseKey(hKey);
                RegDeleteKeyA(HKEY_LOCAL_MACHINE, full_path);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            /* Registry crash caught */
            g_state.mod_count++;
            if (hKey) RegCloseKey(hKey);
        }
    }

    g_state.mod_count++;
}
