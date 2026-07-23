/*
 * LEVIATHAN — TRANSPORT: WEBSOCKET OVER TLS
 *
 * This is the workhorse transport. Reliable on virtually every network
 * with an outbound 443 path, blends with benign browser traffic at the
 * TLS layer. The default exchange() is sufficient: TLS framing through
 * transports.c already provides OP-record-based binary framing, and
 * NetMsg::payload is treated as binary.
 *
 * TODO: implement RFC6455 upgrade (Sec-WebSocket-Key/Accept) + frame
 * masking if the deployment requires true WebSocket interop rather
 * than just "TLS over 443 that walks through WAFs".
 */
#include "../../include/leviathan.h"
#include "../../include/network.h"
#include "../transport.h"

const struct Transport lv_transport_websocket_tls = {
    PROTO_WEBSOCKET, "websocket",
    NET_CAP_STREAM | NET_CAP_TLS | NET_CAP_LOW_LAT,
    lv_transport_default_init, lv_transport_default_probe,
    lv_transport_default_shutdown, lv_transport_default_exchange,
    lv_transport_default_send, lv_transport_default_recv,
    lv_transport_default_dial,
    NET_DOWN, 85, 0
};

