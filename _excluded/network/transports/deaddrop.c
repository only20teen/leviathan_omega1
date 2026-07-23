/*
 * LEVIATHAN — TRANSPORT: DEADDROP
 *
 * Lowest-tier fallback — used only when every other transport fails.
 * stego/ owns the actual carrier (DNS TXT) channel; we route into it
 * from the exchange() op. probe() always returns 1 because the dead-
 * drop channel is always "available" (it's local DNS egress). The
 * reliability is intentionally 20 so every other transport is tried
 * first.
 *
 * The router falls through to exchange() here after every registered
 * transport has refused. send/recv/dial are inherited from the default
 * TCP transport so a router with extra context can still use them if
 * it ever needs to (it shouldn't — stego never sets up a real socket).
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

extern void lv_stego_dns_txt(u8 *data, u32 len);

static int deaddrop_probe(void) { return 1; }

static int deaddrop_exchange(const NetEndpoint *ep,
                             const NetMsg *out,
                             u8 *reply, u32 reply_cap)
{
    u32 msg_len;
    (void)ep; (void)reply; (void)reply_cap;
    if (!out) return 0;
    if (out->payload_len > sizeof(out->payload)) return 0;
    msg_len = (u32)sizeof(NetMsg) - (u32)sizeof(out->payload) + out->payload_len;
    if (msg_len > sizeof(NetMsg)) msg_len = (u32)sizeof(NetMsg);
    lv_stego_dns_txt((u8 *)out, msg_len);
    /* One-way channel; no inbound reply. */
    return (int)msg_len;
}

const struct Transport lv_transport_deaddrop = {
    PROTO_DEADDROP, "deaddrop",
    NET_CAP_BCAST,                       /* always-available last resort */
    lv_transport_default_init,
    deaddrop_probe,
    lv_transport_default_shutdown,
    deaddrop_exchange,
    lv_transport_default_send,           /* unused — stego is one-way    */
    lv_transport_default_recv,           /* unused                        */
    lv_transport_default_dial,           /* unused — never actually sockets */
    NET_DOWN, 20, 0
};

