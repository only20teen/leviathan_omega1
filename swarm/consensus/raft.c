/*
 * LEVIATHAN — RAFT CONSENSUS
 * Leader election + heartbeat + log replication.
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_raft_init(void) {
    g_raft.state = RAFT_FOLLOWER;
    g_raft.term = 0;
    g_raft.voted_for = 0;
    g_raft.votes_received = 0;
    g_raft.commit_index = 0;
    g_raft.last_applied = 0;
    g_raft.log_head = 0;
    g_raft.log_tail = 0;
    g_raft.last_heartbeat = GetTickCount64();
    {
        u32 i;
        for (i = 0; i < SW_MAX_PEERS; i++) {
            g_raft.next_index[i] = 1;
            g_raft.match_index[i] = 0;
        }
    }
}

void sw_raft_tick(void) {
    u64 now = GetTickCount64();
    u8 buf[64];
    u32 i;

    switch (g_raft.state) {
    case RAFT_FOLLOWER:
        if ((now - g_raft.last_heartbeat) > g_raft.election_timeout) {
            g_raft.state = RAFT_CANDIDATE;
            g_raft.term++;
            g_raft.voted_for = g_raft.node_id;
            g_raft.votes_received = 1;
            g_raft.last_heartbeat = now;
            for (i = 0; i < g_state.peer_count; i++) {
                *(u64*)buf = g_raft.term;
                *(u32*)(buf + 8) = g_raft.node_id;
                *(u32*)(buf + 12) = (u32)g_state.peer_count;
                sw_send(SW_CHAN_QUIC, i, buf, 16);
            }
        }
        break;

    case RAFT_CANDIDATE:
        if ((now - g_raft.last_heartbeat) > g_raft.election_timeout) {
            /* timed out — start new term */
            g_raft.term++;
            g_raft.voted_for = g_raft.node_id;
            g_raft.votes_received = 1;
            g_raft.last_heartbeat = now;
        }
        if (g_raft.votes_received >= SW_QUORUM_THRESHOLD ||
            g_raft.votes_received > (g_state.peer_count / 2)) {
            sw_raft_become_leader();
        }
        break;

    case RAFT_LEADER:
        if ((now - g_raft.last_heartbeat) > SW_RAFT_HEARTBEAT) {
            for (i = 0; i < g_state.peer_count; i++) {
                *(u64*)buf = g_raft.term;
                *(u32*)(buf + 8) = g_raft.node_id;
                *(u32*)(buf + 12) = g_raft.commit_index;
                sw_send(SW_CHAN_QUIC, i, buf, 16);
            }
            g_raft.last_heartbeat = now;
        }
        break;
    }
}

void sw_raft_become_leader(void) {
    g_raft.state = RAFT_LEADER;
    g_raft.last_heartbeat = GetTickCount64();
    {
        u32 i;
        for (i = 0; i < SW_MAX_PEERS; i++)
            g_raft.next_index[i] = g_raft.commit_index + 1;
    }
}

void sw_raft_append_entry(u8 cmd, u8 *data, u32 len) {
    u8 buf[SW_MSG_MAX];
    u32 i;

    if (g_raft.state != RAFT_LEADER) return;
    if (len > SW_MSG_MAX - 16) len = SW_MSG_MAX - 16;

    *(u64*)buf = g_raft.term;
    *(u32*)(buf + 8) = g_raft.commit_index + 1;
    buf[12] = cmd;
    *(u32*)(buf + 13) = len;
    if (data && len) memcpy(buf + 17, data, len);

    for (i = 0; i < g_state.peer_count; i++)
        sw_send(SW_CHAN_QUIC, i, buf, 17 + len);

    g_raft.commit_index++;
}
