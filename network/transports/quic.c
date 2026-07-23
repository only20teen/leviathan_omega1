/*
 * LEVIATHAN — TRANSPORT: QUIC
 *
 * Top-reliability transport — QUIC's connection migration and 0-RTT
 * resume make it the preferred primary C2 channel. The default TCP
 * transport is used until a native lsquic/quinn based impl is wired
 * in; behaviour is identical for the router because the contract is
 * the same.
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_quic = {
    PROTO_QUIC, "quic",
    NET_CAP_DGRAM | NET_CAP_TLS | NET_CAP_LOW_LAT,
    lv_transport_default_init, lv_transport_default_probe,
    lv_transport_default_shutdown, lv_transport_default_exchange,
    lv_transport_default_send, lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN, 95, 0
};

