/*
 * LEVIATHAN — CONSCIOUSNESS DEPTH METER
 *
 * Computes the integrated information (Phi) across ALL layers.
 * This is the "depth of consciousness" — how integrated the
 * entire cognitive stack is.
 *
 * Math:
 *   Phi_total = min over bipartitions of I(X;Y)
 *   where X and Y are the state vectors of two groups of layers
 *
 *   High Phi_total = deep consciousness (layers are highly integrated)
 *   Low Phi_total  = shallow consciousness (layers are independent)
 *
 *   We approximate this by computing mutual information between
 *   adjacent layers' state vectors and taking the minimum.
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

float consciousness_depth_compute(void) {
    /* Collect state vectors from each layer */
    float states[LAYER_COUNT][LAYER_MAX_STATE] = {0};

    /* Layer -1: Quantum */
    for (u32 i = 0; i < LAYER_MAX_STATE; i++)
        states[0][i] = g_cog.quantum.density_matrix_diag[i];

    /* Layer 0: Physical */
    states[1][0] = g_cog.physical.cpu_load;
    states[1][1] = g_cog.physical.mem_pressure;
    states[1][2] = g_cog.physical.thermal_state;
    for (int i = 3; i < 8; i++)
        states[1][i] = g_cog.physical.resource_vector[i];

    /* Layer 1: Reactive */
    states[2][0] = g_cog.reactive.threat_stimulus;
    states[2][1] = g_cog.reactive.opportunity_stimulus;
    states[2][2] = (float)g_cog.reactive.active_reflex / (float)REFLEX_COUNT;

    /* Layer 2: Tactical */
    states[3][0] = g_cog.tactical.last_reward;
    states[3][1] = g_cog.tactical.exploration_eps;

    /* Layer 3: Strategic */
    states[4][0] = g_cog.strategic.minimax_value;
    states[4][1] = g_cog.strategic.risk_tolerance;

    /* Layer 4: Consciousness */
    states[5][0] = g_cog.conscious.phi;
    states[5][1] = g_cog.conscious.metacognition;
    states[5][2] = g_cog.conscious.awareness_level;

    /* Layer 5: Collective */
    states[6][0] = g_cog.collective.consensus_value;
    states[6][1] = (float)g_cog.collective.peer_count / (float)LAYER_MAX_PEERS;

    /* Layer 6: Transcendent */
    states[7][0] = g_cog.transcendent.betti_numbers[0];
    states[7][1] = g_cog.transcendent.betti_numbers[1];
    states[7][2] = g_cog.transcendent.abstraction_level;

    /* Layer 7: Temporal */
    states[8][0] = g_cog.temporal.kalman_state[0];
    states[8][1] = g_cog.temporal.kalman_covar[0][0];

    /* Layer 8: Dimensional */
    states[9][0] = g_cog.dimensional.functor_strength;
    states[9][1] = g_cog.dimensional.analogy_confidence;

    /* Layer 9: Multiversal */
    states[10][0] = g_cog.multiversal.world_utilities[g_cog.multiversal.current_world];

    /* Layer 10: Void */
    states[11][0] = g_cog.void_state.entropy;
    states[11][1] = g_cog.void_state.nothingness;

    /* Layer 11: Omega */
    states[12][0] = g_cog.omega.distance_to_omega;
    states[12][1] = (float)g_cog.omega.converged;

    /* Compute mutual information between adjacent layers */
    float min_mi = 1e30f;
    for (int i = 0; i < LAYER_COUNT - 1; i++) {
        float hx = layer_math_entropy(states[i], LAYER_MAX_STATE);
        float hy = layer_math_entropy(states[i+1], LAYER_MAX_STATE);

        /* Joint: concatenate */
        float joint[2 * LAYER_MAX_STATE];
        memcpy(joint, states[i], sizeof(float) * LAYER_MAX_STATE);
        memcpy(joint + LAYER_MAX_STATE, states[i+1], sizeof(float) * LAYER_MAX_STATE);
        float hxy = layer_math_entropy(joint, 2 * LAYER_MAX_STATE);

        float mi = hx + hy - hxy;
        if (mi < 0) mi = 0;
        if (mi < min_mi) min_mi = mi;
    }

    /* Also compute the layer-4 self-Phi */
    float layer4_phi = g_cog.conscious.phi;

    /* Total consciousness depth = max of (min inter-layer MI, layer-4 Phi) */
    float depth = fmaxf(min_mi, layer4_phi);

    return depth;
}
