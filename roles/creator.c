/*
 * LEVIATHAN — CREATOR (Tier 4, Innovation)
 * Generative brainstorm role. Synthesizes a corpus-derived token
 * sequence from the global state, feeds it into lv_ai_llm_infer, and
 * selects the argmax action. The chosen category is stashed in
 * g_state.ai_confidence so overmind / zeroday can read the creator's
 * mood without polling the AI subsystem themselves.
 */

#include "../include/roles.h"

void lv_role_creator(void) {
    u8 input[128];
    u32 il = 0;
    *(u32 *)(input + il) = g_state.node_id;          il += 4;
    *(u32 *)(input + il) = g_state.mod_count;        il += 4;
    *(u32 *)(input + il) = g_state.infection_count; il += 4;
    *(u32 *)(input + il) = g_state.cmd_count;        il += 4;
    u64 now = GetTickCount64();
    *(u64 *)(input + il) = now;                       il += 8;

    for (u32 i = il; i < sizeof(input); i++) {
        input[i] = (u8)(((u32)now >> (i & 7)) + i);
    }

    float output[8];
    lv_ai_llm_infer(input, sizeof(input), output, 8);

    u32 argmax = 0;
    for (u32 i = 1; i < 8; i++) {
        if (output[i] > output[argmax]) argmax = i;
    }

    g_state.ai_confidence = output[argmax];

    u8 tick_event[8];
    *(u32 *)(tick_event)     = 0x43524541;       /* "CREA" */
    *(u32 *)(tick_event + 4) = argmax;
    lv_c2_send(tick_event, sizeof(tick_event));
}
