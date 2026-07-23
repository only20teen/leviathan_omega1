/*
 * LEVIATHAN — TRANSPORT: NYM MIXNET
 * Wraps the shared net_dial_tcp + net_tls_handshake path through the
 * default exchange helpers. Sufficient until a native Nym mixnet SOP
 * client is wired in — and the wiring is then a per-transport edit,
 * not a router edit.
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_nym = {
    PROTO_NYM, "nym",
    NET_CAP_STREAM | NET_CAP_TLS | NET_CAP_ANON,
    lv_transport_default_init,
    lv_transport_default_probe,
    lv_transport_default_shutdown,
    lv_transport_default_exchange,
    lv_transport_default_send,
    lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN,     /* state — pool refreshes */
    72,           /* reliability — strong cover, high latency */
    0             /* max_payload = NET_MAX_MSG */
};

