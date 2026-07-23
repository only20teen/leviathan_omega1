/*
 * LAYER 10: VOID — Empty set, potentiality, creation ex nihilo
 *
 * The null layer. Emptiness. When all else fails, the void
 * generates new approaches from nothing.
 * Math: Von Neumann hierarchy
 *   V_0 = empty set
 *   V_{n+1} = power set of V_n
 *   From nothing: nothing -> {nothing} -> {nothing,{nothing}} -> ...
 *   Entropy of void = maximum (all states equally likely)
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer10_void_init(void) {
    Layer10State *s = &g_cog.void_state;
    memset(s, 0, sizeof(*s));

    /* Start in maximum entropy (undecided) */
    s->entropy = log2f((float)LAYER_MAX_STATE);  /* max entropy */
    s->von_neumann_rank = 0;   /* V_0 = empty set */
    s->nothingness = 1.0f;     /* pure void */
    s->generations = 0;

    /* All potential states equally likely */
    float uniform = 1.0f / (float)LAYER_MAX_STATE;
    for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
        s->potential_states[i] = uniform;
    }
}

void layer10_void_process(void) {
    Layer10State *s = &g_cog.void_state;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_VOID + 1)], &msg)) {
        switch (msg.type) {
            case MSG_COUNTERFACTUAL: {
                /* Counterfactual worlds trigger void generation */
                s->nothingness = fminf(1.0f, s->nothingness + 0.1f);
                break;
            }
            default: break;
        }
    }

    /* If the system is stuck (low phi, low awareness, no changes),
     * the void generates new potential states */
    float stuckness = 1.0f - g_cog.conscious.awareness_level;
    float stagnation = (g_cog.global_tick % 100 == 0) ? 1.0f : 0.0f;

    if (stuckness > 0.7f || stagnation > 0.5f) {
        /* Generate from void: increase von Neumann rank */
        s->von_neumann_rank++;
        s->generations++;
        s->nothingness = fmaxf(0.0f, s->nothingness - 0.1f);

        /* Create new potential states via power set iteration:
         * each existing state spawns new combinations */
        u32 seed = (u32)(g_cog.global_tick ^ (s->generations << 8));
        for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
            seed = seed * 1103515245u + 12345u;
            s->potential_states[i] += ((float)(seed >> 16) / (float)0xFFFF - 0.5f) * 0.1f;
            if (s->potential_states[i] < 0.0f) s->potential_states[i] = 0.0f;
        }
        layer_math_normalize(s->potential_states, LAYER_MAX_STATE);

        /* Entropy decreases as the void actualizes */
        s->entropy = layer_math_entropy(s->potential_states, LAYER_MAX_STATE);

        /* Report generation upward */
        u8 report[2];
        report[0] = (u8)(s->nothingness * 255.0f);
        report[1] = (u8)(s->entropy * 10.0f);
        layer_send_up(LAYER_VOID, MSG_VOID_GENERATE,
                      report, sizeof(report), PRIO_LOW);
    } else {
        /* System is active — void recedes */
        s->nothingness = fmaxf(0.0f, s->nothingness - 0.01f);
        s->entropy = fminf(log2f((float)LAYER_MAX_STATE), s->entropy + 0.01f);
    }
}
