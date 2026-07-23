/*
 * LEVIATHAN — LAYER INTEGRATION
 *
 * Wires the 12-layer cognitive stack into the Leviathan main loop.
 * Provides initialization and per-tick processing.
 * Routes messages between layers and syncs with g_state.
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"

void layer_integration_init(void) {
    /* Initialize the full cognitive stack */
    cognitive_stack_init();

    /* Send initial tick to all layers */
    layer_broadcast(LAYER_PHYSICAL, MSG_TICK, (const u8*)"init", 4, PRIO_NORMAL);
}

void layer_integration_tick(void) {
    /* Drive one tick through the entire stack */
    cognitive_stack_tick();

    /* Sync g_state with cognitive stack outputs */
    /* Layer 1 (reactive) drives mode changes */
    /* Layer 2 (tactical) drives action selection */
    /* Layer 4 (conscious) drives ai_confidence */

    /* If consciousness reports low awareness, boost exploration */
    if (g_cog.conscious.awareness_level < 0.3f) {
        g_cog.tactical.exploration_eps = fminf(0.3f,
            g_cog.tactical.exploration_eps + 0.01f);
    } else {
        /* Decay exploration when aware */
        g_cog.tactical.exploration_eps = fmaxf(0.05f,
            g_cog.tactical.exploration_eps - 0.001f);
    }

    /* If omega converged, the system is stable — reduce activity */
    if (g_cog.omega.converged) {
        if (g_state.mode == MODE_ACTIVE) {
            g_state.mode = MODE_PASSIVE;
        }
    }

    /* If temporal layer predicts rising threat, preemptively enter stealth */
    if (g_cog.temporal.kalman_state[0] > 0.6f &&
        g_state.threat_level < 0.5f) {
        g_state.mode = MODE_STEALTH;
    }
}
