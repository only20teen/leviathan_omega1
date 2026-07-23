/*
 * LEVIATHAN — INTER-LAYER MESSAGE PROTOCOL
 *
 * Binary heap priority queue + routing.
 * Messages flow upward (abstraction), downward (instantiation),
 * laterally (same layer), or broadcast (all layers).
 *
 * Priority: CRITICAL > HIGH > NORMAL > LOW
 * Within same priority: FIFO (insertion order via trace_id)
 *
 * The queue is a binary min-heap keyed by (priority, trace_id).
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"

/* Global cognitive stack instance */
CognitiveStack g_cog = {0};

/* ═══════ Message Queue (Binary Heap) ═══════ */

void msgq_init(LayerMsgQueue *q) {
    q->count = 0;
}

/* Heap comparison: lower priority value = higher priority.
 * Tie-break by trace_id (lower = earlier = processed first). */
static int msgq_less(const LayerMsg *a, const LayerMsg *b) {
    if (a->priority != b->priority) return a->priority < b->priority;
    return a->trace_id < b->trace_id;
}

/* Swap two messages */
static void msgq_swap(LayerMsg *a, LayerMsg *b) {
    LayerMsg tmp = *a;
    *a = *b;
    *b = tmp;
}

/* Sift up (after push) */
static void msgq_sift_up(LayerMsgQueue *q, u32 i) {
    while (i > 0) {
        u32 parent = (i - 1) / 2;
        if (msgq_less(&q->msgs[i], &q->msgs[parent])) {
            msgq_swap(&q->msgs[i], &q->msgs[parent]);
            i = parent;
        } else {
            break;
        }
    }
}

/* Sift down (after pop) */
static void msgq_sift_down(LayerMsgQueue *q, u32 i) {
    u32 left, right, smallest;
    while (1) {
        left = 2 * i + 1;
        right = 2 * i + 2;
        smallest = i;

        if (left < q->count && msgq_less(&q->msgs[left], &q->msgs[smallest]))
            smallest = left;
        if (right < q->count && msgq_less(&q->msgs[right], &q->msgs[smallest]))
            smallest = right;

        if (smallest != i) {
            msgq_swap(&q->msgs[i], &q->msgs[smallest]);
            i = smallest;
        } else {
            break;
        }
    }
}

void msgq_push(LayerMsgQueue *q, const LayerMsg *m) {
    if (q->count >= LAYER_QUEUE_SIZE) return;  /* drop on overflow */
    q->msgs[q->count] = *m;
    q->count++;
    msgq_sift_up(q, q->count - 1);
}

int msgq_pop(LayerMsgQueue *q, LayerMsg *out) {
    if (q->count == 0) return 0;
    *out = q->msgs[0];
    q->count--;
    if (q->count > 0) {
        q->msgs[0] = q->msgs[q->count];
        msgq_sift_down(q, 0);
    }
    return 1;
}

/* ═══════ Message Routing ═══════ */

/* Convert layer index (-1..11) to queue index (0..12) */
static u32 layer_to_idx(i8 layer) {
    return (u32)(layer + 1);  /* -1 → 0, 0 → 1, ..., 11 → 12 */
}

void layer_send(const LayerMsg *msg) {
    if (!msg) return;

    /* Stamp with trace_id and timestamp */
    LayerMsg m = *msg;
    m.trace_id = g_cog.next_trace_id++;
    m.timestamp = g_cog.global_tick;

    if (m.dir == MSG_BROADCAST) {
        /* Push to all layer queues */
        for (u32 i = 0; i < LAYER_COUNT; i++) {
            msgq_push(&g_cog.queues[i], &m);
        }
    } else if (m.to_layer >= -1 && m.to_layer <= 11) {
        /* Push to specific layer */
        u32 idx = layer_to_idx(m.to_layer);
        msgq_push(&g_cog.queues[idx], &m);
    }
}

void layer_send_up(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio) {
    LayerMsg m = {0};
    m.from_layer = from;
    m.to_layer = from + 1;
    m.dir = MSG_UPWARD;
    m.priority = prio;
    m.type = type;
    m.length = (len > 256) ? 256 : len;
    if (data && m.length > 0) memcpy(m.payload, data, m.length);
    layer_send(&m);
}

void layer_send_down(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio) {
    LayerMsg m = {0};
    m.from_layer = from;
    m.to_layer = from - 1;
    m.dir = MSG_DOWNWARD;
    m.priority = prio;
    m.type = type;
    m.length = (len > 256) ? 256 : len;
    if (data && m.length > 0) memcpy(m.payload, data, m.length);
    layer_send(&m);
}

void layer_broadcast(i8 from, MsgType type, const u8 *data, u32 len, MsgPriority prio) {
    LayerMsg m = {0};
    m.from_layer = from;
    m.to_layer = -1;  /* broadcast flag */
    m.dir = MSG_BROADCAST;
    m.priority = prio;
    m.type = type;
    m.length = (len > 256) ? 256 : len;
    if (data && m.length > 0) memcpy(m.payload, data, m.length);
    layer_send(&m);
}

/* ═══════ Stack Lifecycle ═══════ */

void cognitive_stack_init(void) {
    memset(&g_cog, 0, sizeof(g_cog));

    /* Init all message queues */
    for (u32 i = 0; i < LAYER_COUNT; i++) {
        msgq_init(&g_cog.queues[i]);
    }

    /* Init each layer */
    layer_neg1_quantum_init();
    layer0_physical_init();
    layer1_reactive_init();
    layer2_tactical_init();
    layer3_strategic_init();
    layer4_consciousness_init();
    layer5_collective_init();
    layer6_transcendent_init();
    layer7_temporal_init();
    layer8_dimensional_init();
    layer9_multiversal_init();
    layer10_void_init();
    layer11_omega_init();

    g_cog.global_tick = 0;
    g_cog.initialized = 1;
}

void cognitive_stack_tick(void) {
    if (!g_cog.initialized) return;

    g_cog.global_tick++;

    /* Process all layers bottom-up (quantum → omega) */
    layer_neg1_quantum_process();
    layer0_physical_process();
    layer1_reactive_process();
    layer2_tactical_process();
    layer3_strategic_process();
    layer4_consciousness_process();
    layer5_collective_process();
    layer6_transcendent_process();
    layer7_temporal_process();
    layer8_dimensional_process();
    layer9_multiversal_process();
    layer10_void_process();
    layer11_omega_process();
}

void cognitive_stack_shutdown(void) {
    /* Flush all queues */
    for (u32 i = 0; i < LAYER_COUNT; i++) {
        g_cog.queues[i].count = 0;
    }
    g_cog.initialized = 0;
}
