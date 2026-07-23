/*
 * LEVIATHAN — TRANSPORT: WIREGUARD
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_wireguard = {
    PROTO_WIREGUARD, "wireguard",
    NET_CAP_DGRAM | NET_CAP_TLS,
    lv_transport_default_init, lv_transport_default_probe,
    lv_transport_default_shutdown, lv_transport_default_exchange,
    lv_transport_default_send, lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN, 75, 0
};

