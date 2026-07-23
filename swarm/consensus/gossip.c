/*
 * LEVIATHAN — GOSSIP PROTOCOL
 * Random fan-out spread for metadata sync between swarm peers.
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

static GossipMessage s_last_msg = {0};
static u32            s_round = 0;

void sw_gossip_init(void) {
    memset(&s_last_msg, 0, sizeof(s_last_msg));
    s_round = 0;
}

void sw_gossip_spread(void) {
    GossipMessage msg;
    u32 i, target, fanout;
    u8 entropy;

    msg.version = ++s_round;
    msg.node_id = g_state.node_id;
    msg.infection_count = g_state.infection_count;
    msg.peer_count = g_state.peer_count;
    msg.mode = g_state.mode;
    msg.threat_level = g_state.threat_level;
    msg.timestamp = GetTickCount64();

    lv_crypto_sign((u8*)&msg,
                   offsetof(GossipMessage, signature),
                   msg.signature,
                   &(u32){DILITHIUM_SIGBYTES});

    s_last_msg = msg;

    if (g_state.peer_count == 0) return;
    fanout = (g_state.peer_count < SW_GOSSIP_FANOUT)
                 ? g_state.peer_count
                 : SW_GOSSIP_FANOUT;

    lv_crypto_random(&entropy, 1);
    target = entropy % g_state.peer_count;
    for (i = 0; i < fanout; i++) {
        sw_send(SW_CHAN_UDP_GOSSIP,
                (target + i) % g_state.peer_count,
                (u8*)&msg, sizeof(msg));
    }
}

void sw_gossip_receive(const GossipMessage *msg) {
    if (!msg) return;

    /* signature verification */
    u32 siglen = DILITHIUM_SIGBYTES;
    if (!lv_crypto_verify((u8*)msg,
                          offsetof(GossipMessage, signature),
                          (u8*)msg->signature, siglen))
        return;

    if (msg->version < s_last_msg.version) return; /* stale */

    /* state merge: weighted average */
    g_state.infection_count = (g_state.infection_count + msg->infection_count) / 2;
    if (msg->threat_level > g_state.threat_level)
        g_state.threat_level = msg->threat_level;
    if (msg->peer_count > g_state.peer_count)
        g_state.peer_count = msg->peer_count;

    /* relay (re-broadcast once) */
    if (msg->version != s_last_msg.version) {
        s_last_msg = *msg;
        sw_gossip_spread();
    }
}
