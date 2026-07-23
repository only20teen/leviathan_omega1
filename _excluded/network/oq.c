/*
 * LEVIATHAN — OUTBOUND QUEUE + OBSERVABILITY
 *
 * Implements the include/network.h contract:
 *   NetOQEntry g_net_oq[NET_OQ_CAP];
 *   u32        g_net_oq_count;
 *   int  net_oq_push     (const NetMsg *m);
 *   int  net_oq_pop      (NetMsg *out);
 *   void net_oq_drop     (u32 seq);
 *   void net_oq_drain    (void);
 *   void net_status_report(void);
 *
 * A FIFO today — adequate for beacon-rate traffic (one beacon per
 * LV_BEACON_INTERVAL). When the relay role goes online we'll swap this
 * for a per-(seq, dst_id) priority queue. Outbound queue entries remain
 * on disk in a future hardened variant; this in-memory form is enough
 * to ride out a transient transport outage without dropping telemetry.
 */

#include "../include/leviathan.h"
#include "../include/network.h"

NetOQEntry g_net_oq[NET_OQ_CAP];
u32        g_net_oq_count = 0;

int net_oq_push(const NetMsg *m)
{
    u32 i;
    if (!m) return 0;
    /* Drop duplicate seq inserts — NMT_ACK retransmits can recurse. */
    for (i = 0; i < g_net_oq_count; i++)
        if (g_net_oq[i].msg.seq == m->seq && g_net_oq[i].msg.type == m->type)
            return 1;
    if (g_net_oq_count >= NET_OQ_CAP) return 0;
    g_net_oq[g_net_oq_count].msg        = *m;
    g_net_oq[g_net_oq_count].queued_at  = GetTickCount64();
    g_net_oq[g_net_oq_count].attempts   = 0;
    g_net_oq_count++;
    return 1;
}

int net_oq_pop(NetMsg *out)
{
    u32 i;
    if (!out || g_net_oq_count == 0) return 0;
    *out = g_net_oq[0].msg;
    g_net_oq[0].attempts++;
    /* Shift down. */
    for (i = 1; i < g_net_oq_count; i++)
        g_net_oq[i - 1] = g_net_oq[i];
    g_net_oq_count--;
    return 1;
}

void net_oq_drop(u32 seq)
{
    u32 i, j;
    for (i = 0; i < g_net_oq_count; ) {
        if (g_net_oq[i].msg.seq == seq) {
            for (j = i + 1; j < g_net_oq_count; j++)
                g_net_oq[j - 1] = g_net_oq[j];
            g_net_oq_count--;
        } else {
            i++;
        }
    }
}

void net_oq_drain(void)
{
    g_net_oq_count = 0;
}

void net_status_report(void)
{
    /* A no-op by design; tooling can hook this via the persist module if
     * runtime introspection is needed. Kept here to honour the contract. */
}
