/*
 * LEVIATHAN — TRANSPORT: I2P
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_i2p = {
    PROTO_I2P, "i2p",
    NET_CAP_STREAM | NET_CAP_TLS | NET_CAP_ANON,
    lv_transport_default_init, lv_transport_default_probe,
    lv_transport_default_shutdown, lv_transport_default_exchange,
    lv_transport_default_send, lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN, 65, 0
};

