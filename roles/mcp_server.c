/*
 * LEVIATHAN — MCP SERVER (Tier 5, Swarm)
 * Model Context Protocol gateway. Accepts a request via lv_c2_recv,
 * routes it to the appropriate AI subsystem (LLM infer / RL policy /
 * anomaly check), and ships the response back via lv_c2_send.
 *
 * Framing: 4-byte route tag + variable payload.
 */

#include "../include/roles.h"

enum {
    MCP_ROUTE_INFER = 0x4D435000,   /* "MCP\0" — LLM infer request */
    MCP_ROUTE_RL    = 0x4D435001,   /* RL policy consult            */
    MCP_ROUTE_ANOM  = 0x4D435002    /* anomaly check                */
};

void lv_role_mcp_server(void) {
    u8 *req = NULL;
    u32 req_len = 0;
    if (!lv_c2_recv(&req, &req_len) || !req || req_len < 4) {
        if (req) HeapFree(GetProcessHeap(), 0, req);
        return;
    }

    u32 route = *(u32 *)req;
    u8 *body = req + 4;
    u32 body_len = req_len - 4;

    u8 reply[256];
    u32 rlen = 0;

    switch (route) {
        case MCP_ROUTE_INFER: {
            float output[8];
            lv_ai_llm_infer(body, body_len, output, 8);
            memcpy(reply, output, sizeof(output));
            rlen = sizeof(output);
            break;
        }
        case MCP_ROUTE_RL: {
            int action = lv_ai_rl_choose_action();
            *(int *)reply = action;
            rlen = sizeof(int);
            break;
        }
        case MCP_ROUTE_ANOM: {
            if (body_len >= 4 * sizeof(float)) {
                float features[4];
                memcpy(features, body, sizeof(features));
                float score = lv_ai_anomaly_check(features);
                *(float *)reply = score;
                rlen = sizeof(float);
            }
            break;
        }
        default:
            reply[0] = 0xFF;
            rlen = 1;
            break;
    }

    if (rlen > 0) lv_c2_send(reply, rlen);
    HeapFree(GetProcessHeap(), 0, req);
}
