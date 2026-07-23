/*
 * LEVIATHAN — TWELVE LAYER COGNITIVE STACK ENTRY POINT
 *
 * Initializes and drives the full 12-layer stack.
 * Called from lv_main_loop() once per tick.
 *
 * The stack processes bottom-up each tick:
 *   Quantum → Physical → Reactive → Tactical → Strategic →
 *   Consciousness → Collective → Transcendent → Temporal →
 *   Dimensional → Multiversal → Void → Omega
 *
 * Each layer receives messages from below, processes its math model,
 * and sends results upward. The integration layer syncs with g_state.
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"

void seven_layers_main(void) {
    /* Initialize the cognitive stack on first call */
    if (!g_cog.initialized) {
        layer_integration_init();
    }

    /* Drive one tick through all 12 layers */
    layer_integration_tick();

    /* Periodically compute consciousness depth */
    if (g_cog.global_tick % 100 == 0) {
        float depth = consciousness_depth_compute();

        /* Feed depth back into layer 4 as self-assessment */
        g_cog.conscious.phi = depth;

        /* Update g_state with the latest consciousness depth */
        g_state.ai_confidence = depth;
    }

    /* If omega has converged and threat is low, the system is stable */
    if (g_cog.omega.converged && g_state.threat_level < 0.2f) {
        /* System has reached equilibrium — safe to reduce activity */
        if (g_state.mode == MODE_ACTIVE) {
            g_state.mode = MODE_PASSIVE;
        }
    }

    /* If the void is generating new states (stuck system), boost exploration */
    if (g_cog.void_state.nothingness > 0.7f) {
        g_cog.tactical.exploration_eps = 0.3f;
    }
}
