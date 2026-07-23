/*
 * LEVIATHAN — TRANSPORT: IPFS
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_ipfs = {
    PROTO_IPFS, "ipfs",
    NET_CAP_STREAM | NET_CAP_TLS | NET_CAP_BCAST,
    lv_transport_default_init, lv_transport_default_probe,
    lv_transport_default_shutdown, lv_transport_default_exchange,
    lv_transport_default_send, lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN, 58, 0
};

