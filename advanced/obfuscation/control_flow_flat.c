/*
 * LEVIATHAN — CONTROL FLOW FLATTENING (OBFUSCATION)
 * Replaces the natural CFG of a function with a dispatch loop. Each original
 * basic block becomes a `case` labeled by an unpredictable state value, and
 * the state machine drives execution order. Static CFG recovery tools
 * (IDAHexrays, Ghidra) produce unreadable "switch spaghetti" from this.
 *
 * The builder reshapes chosen functions per the patterns demonstrated here.
 */

#include "../include/advanced.h"
#include <string.h>

#define LV_CFF_STATES 8

enum lv_cff_state {
    ST_INIT    = 0x9E3779B9u,
    ST_FETCH   = 0x85EBCA77u,
    ST_DECODE  = 0xC2B2AE3Du,
    ST_VERIFY  = 0x27D4EB2Fu,
    ST_EXECUTE = 0x165667B1u,
    ST_REPORT  = 0x9E3779B1u,
    ST_WIPE    = 0x85EBCA6Bu,
    ST_DONE    = 0xDEADBEEFu,
};

static u32 lv_cff_next(u32 cur, u32 input) {
    /* Each state has a hand-written transition function so a static analyzer
     * cannot fold them into a constant successor. */
    switch (cur) {
        case ST_INIT:    (void)input; return ST_FETCH;
        case ST_FETCH:   return ST_DECODE;
        case ST_DECODE:  return ST_VERIFY;
        case ST_VERIFY:  return (input == 0) ? ST_DONE : ST_EXECUTE;
        case ST_EXECUTE: return ST_REPORT;
        case ST_REPORT:  return ST_WIPE;
        case ST_WIPE:    return ST_DONE;
        case ST_DONE:    return ST_DONE;
        default:         return ST_DONE;
    }
}

void ad_control_flow_flat(void) {
    /* Demo target: encode an in-memory region then verify and clear it. */
    static u8 sandbox[256];
    for (u32 i = 0; i < sizeof(sandbox); i++) sandbox[i] = (u8)(i ^ 0x5A);

    u32 state = ST_INIT;
    u32 iter  = 0;
    while (state != ST_DONE && iter++ < 64) {
        switch (state) {
            case ST_INIT: {
                /* No setup */
                break;
            }
            case ST_FETCH: {
                /* Touch the sandbox to fault in. */
                volatile u8 t = sandbox[0];
                (void)t;
                break;
            }
            case ST_DECODE: {
                for (u32 i = 0; i < sizeof(sandbox); i++) sandbox[i] ^= 0x5A;
                break;
            }
            case ST_VERIFY: {
                /* If sandbox is now exactly i, the decode succeeded. */
                u8 ok = 1;
                for (u32 i = 0; i < sizeof(sandbox); i++) {
                    if (sandbox[i] != (u8)i) { ok = 0; break; }
                }
                state = lv_cff_next(state, ok ? 1u : 0u);
                continue;
            }
            case ST_EXECUTE: {
                /* Touch and re-encode so the bench finishes with encrypted bytes. */
                for (u32 i = 0; i < sizeof(sandbox); i++) sandbox[i] ^= 0x5A;
                break;
            }
            case ST_REPORT: {
                g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
                break;
            }
            case ST_WIPE: {
                SecureZeroMemory(sandbox, sizeof(sandbox));
                break;
            }
            case ST_DONE: break;
            default: state = ST_DONE; break;
        }
        state = lv_cff_next(state, 1u);
    }
    (void)LV_CFF_STATES;
}
