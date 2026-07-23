/*
 * LEVIATHAN — CUSTOM RLE PACKER
 * Plain run-length-encoding compressor for low-entropy payloads (NOP-sleds,
 * zero-padded .bss, stack-fill). Tiny and dependency-free.
 *
 * Format: alternating (run:u8, value:u8) pairs. A 0-run terminates the stream.
 * Encoder handles escapes via a run-length cap of 255 per chunk.
 */

#include "../include/advanced.h"
#include <string.h>

#define LV_RLE_MAX     (256 * 1024)
#define LV_RLE_OUT_CAP 2

static u32 rle_encode(const u8 *in, u32 n, u8 *out, u32 out_max) {
    u32 i = 0, o = 0;
    while (i < n) {
        u8 c = in[i]; u32 run = 1;
        while (i + run < n && in[i + run] == c && run < 255) run++;
        if (o + LV_RLE_OUT_CAP > out_max) return 0;
        out[o++] = (u8)run;
        out[o++] = c;
        i += run;
    }
    return o;
}

static u32 rle_decode(const u8 *in, u32 n, u8 *out, u32 out_max) {
    u32 i = 0, o = 0;
    while (i + 1 < n) {
        u32 run = in[i++]; u8 c = in[i++];
        if (run == 0) break;
        for (u32 k = 0; k < run && o < out_max; k++) out[o++] = c;
    }
    return o;
}

void ad_custom_rle(void) {
    /* Build a synthetic high-redundancy buffer; compress + verify. */
    static u8 input[65536];
    for (u32 i = 0; i < sizeof(input); i++) {
        input[i] = (u8)((i % 256) & 0x3);   /* only 4 distinct values -> great RLE ratio */
    }

    u8 *packed = (u8 *)VirtualAlloc(NULL, LV_RLE_MAX,
                                       MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!packed) return;

    u32 comp = rle_encode(input, sizeof(input), packed, LV_RLE_MAX);
    if (!comp) { VirtualFree(packed, 0, MEM_RELEASE); return; }

    /* Roundtrip verification. */
    static u8 recovered[65536];
    u32 dec = rle_decode(packed, comp, recovered, sizeof(recovered));
    if (dec == sizeof(input) && memcmp(recovered, input, sizeof(input)) == 0) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }

    VirtualFree(packed, 0, MEM_RELEASE);
}
