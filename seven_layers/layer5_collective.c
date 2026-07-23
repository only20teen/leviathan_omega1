/*
 * LAYER 5: COLLECTIVE — Swarm consensus, gossip protocol
 *
 * Distributed coordination across peers.
 * Math:
 *   Byzantine fault tolerance: tolerate f < n/3 faulty nodes
 *   Consensus: median of peer values (robust to outliers)
 *   Gossip: each node contacts k random peers per round
 *   Convergence: O(log n) rounds
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer5_collective_init(void) {
    Layer5State *s = &g_cog.collective;
    memset(s, 0, sizeof(*s));

    s->peer_count = 0;
    s->consensus_round = 0;
    s->consensus_value = 0.0f;
    s->gossip_rate = 3.0f;  /* contacts per round */
    s->faulty_count = 0;

    for (u32 i = 0; i < LAYER_MAX_PEERS; i++) {
        s->peer_estimates[i] = 0.0f;
        s->byzantine_suspected[i] = 0;
    }

    /* Inherit peers from g_state */
    s->peer_count = g_state.peer_count;
}

void layer5_collective_process(void) {
    Layer5State *s = &g_cog.collective;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_COLLECTIVE + 1)], &msg)) {
        switch (msg.type) {
            case MSG_AWARENESS_CHANGE: {
                /* Layer 4 reports system state — this becomes our consensus proposal */
                if (msg.length >= 2) {
                    float our_proposal = (float)msg.payload[1] / 255.0f;
                    s->consensus_value = our_proposal;  /* initial proposal */
                }
                break;
            }
            case MSG_CONSENSUS_REQUEST: {
                /* A peer is requesting our value — respond via swarm gossip */
                if (msg.length >= 4) {
                    u32 peer_id = *(u32*)msg.payload;
                    /* In a full implementation, send our value to this peer */
                    (void)peer_id;
                }
                break;
            }
            case MSG_CONSENSUS_VALUE: {
                /* A peer reported their consensus value */
                if (msg.length >= 4) {
                    u32 peer_id = *(u32*)msg.payload;
                    float peer_val = 0.0f;
                    if (msg.length >= 8) peer_val = *(float*)(msg.payload + 4);

                    if (peer_id < LAYER_MAX_PEERS) {
                        s->peer_estimates[peer_id] = peer_val;
                    }
                }
                break;
            }
            default: break;
        }
    }

    /* Sync peer count from global state */
    s->peer_count = g_state.peer_count;
    if (s->peer_count > LAYER_MAX_PEERS) s->peer_count = LAYER_MAX_PEERS;

    /* Byzantine fault detection:
     * If a peer's estimate deviates significantly from the median,
     * mark them as suspected faulty. */
    if (s->peer_count > 3) {
        /* Compute median of peer estimates */
        float estimates[LAYER_MAX_PEERS];
        u32 valid = 0;
        for (u32 i = 0; i < s->peer_count; i++) {
            if (s->peer_estimates[i] != 0.0f) {
                estimates[valid++] = s->peer_estimates[i];
            }
        }

        if (valid > 2) {
            float median = layer_math_median(estimates, valid);

            /* Suspect peers that deviate > 2x from median */
            s->faulty_count = 0;
            for (u32 i = 0; i < s->peer_count; i++) {
                if (s->peer_estimates[i] != 0.0f) {
                    float dev = fabsf(s->peer_estimates[i] - median);
                    float threshold = fabsf(median) * 0.5f + 0.1f;
                    if (dev > threshold) {
                        s->byzantine_suspected[i] = 1;
                        s->faulty_count++;
                    } else {
                        s->byzantine_suspected[i] = 0;
                    }
                }
            }

            /* Byzantine tolerance: if f < n/3, use median */
            if (s->faulty_count < s->peer_count / 3) {
                s->consensus_value = median;
            }
        }
    }

    /* Gossip: periodically broadcast our consensus value */
    s->consensus_round++;
    if (s->consensus_round % 10 == 0) {
        u8 gossip_data[8];
        memcpy(gossip_data, &g_state.node_id, 4);
        memcpy(gossip_data + 4, &s->consensus_value, 4);
        layer_broadcast(LAYER_COLLECTIVE, MSG_CONSENSUS_VALUE,
                        gossip_data, sizeof(gossip_data), PRIO_LOW);

        /* Also use Leviathan's swarm gossip */
        u8 swarm_data[8];
        memcpy(swarm_data, &s->consensus_value, 4);
        *(u32*)(swarm_data + 4) = s->consensus_round;
        lv_swarm_gossip(swarm_data, 8);
    }

    /* Report consensus upward */
    u8 report[4];
    memcpy(report, &s->consensus_value, 4);
    layer_send_up(LAYER_COLLECTIVE, MSG_CONSENSUS_VALUE,
                  report, sizeof(report), PRIO_NORMAL);
}
