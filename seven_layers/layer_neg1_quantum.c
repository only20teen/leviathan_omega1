/*
 * LAYER -1: QUANTUM FOAM — Superposition substrate
 *
 * Below physical. Information-theoretic bedrock.
 * State = superposition vector |psi> = sum alpha_i |s_i>
 * Collapse: when observed (stimulus), state collapses to
 * highest-amplitude branch via Born rule P(i) = |alpha_i|^2
 * Entropy: S = -Tr(rho log rho) measures uncertainty
 */

#include "../include/leviathan.h"
#include "../include/seven_layers.h"
#include <math.h>

void layer_neg1_quantum_init(void) {
    LayerQuantumState *s = &g_cog.quantum;
    memset(s, 0, sizeof(*s));

    /* Start in maximum superposition — uniform amplitudes */
    float amp = 1.0f / sqrtf((float)LAYER_MAX_STATE);
    for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
        s->amplitudes[i] = amp;
        s->density_matrix_diag[i] = amp * amp;  /* |alpha|^2 = 1/N */
    }

    /* Von Neumann entropy of maximally mixed state = log2(N) */
    s->von_neumann_entropy = log2f((float)LAYER_MAX_STATE);
    s->coherence = 1.0f;  /* maximum coherence initially */
    s->collapsed = 0;
    s->active_branches = LAYER_MAX_STATE;
}

void layer_neg1_quantum_process(void) {
    LayerQuantumState *s = &g_cog.quantum;

    /* Drain queue */
    LayerMsg msg;
    while (msgq_pop(&g_cog.queues[(u32)(LAYER_QUANTUM + 1)], &msg)) {
        switch (msg.type) {
            case MSG_TICK: {
                /* Normalized decay toward uniform (re-superposition) */
                float decay = 0.95f;
                for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                    s->amplitudes[i] = decay * s->amplitudes[i] +
                        (1.0f - decay) * (1.0f / sqrtf((float)LAYER_MAX_STATE));
                }
                /* Renormalize */
                float norm = 0.0f;
                for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                    float a = s->amplitudes[i];
                    norm += a * a;
                }
                norm = sqrtf(norm);
                if (norm > 1e-10f) {
                    for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                        s->amplitudes[i] /= norm;
                        s->density_matrix_diag[i] = s->amplitudes[i] * s->amplitudes[i];
                    }
                }
                /* Recompute entropy */
                s->von_neumann_entropy = layer_math_entropy(s->density_matrix_diag, LAYER_MAX_STATE);
                s->collapsed = 0;
                break;
            }

            case MSG_THREAT_DETECTED: {
                /* Collapse: concentrate amplitude on survival states */
                float collapse_rate = 0.8f;
                for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                    /* Bias toward low-index states (survival) */
                    float bias = (i < 8) ? 1.5f : 0.5f;
                    s->amplitudes[i] *= (1.0f - collapse_rate) + collapse_rate * bias;
                }
                /* Renormalize */
                float norm = 0.0f;
                for (u32 i = 0; i < LAYER_MAX_STATE; i++) norm += s->amplitudes[i] * s->amplitudes[i];
                norm = sqrtf(norm);
                if (norm > 1e-10f)
                    for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                        s->amplitudes[i] /= norm;
                        s->density_matrix_diag[i] = s->amplitudes[i] * s->amplitudes[i];
                    }
                s->collapsed = 1;
                s->von_neumann_entropy = layer_math_entropy(s->density_matrix_diag, LAYER_MAX_STATE);
                s->active_branches = 8;

                /* Notify layer 0 */
                layer_send_up(LAYER_QUANTUM, MSG_THREAT_DETECTED,
                              (const u8*)"collapse", 8, PRIO_CRITICAL);
                break;
            }

            case MSG_OPPORTUNITY_FOUND: {
                /* Expand superposition — more branches become viable */
                float expand = 1.2f;
                for (u32 i = LAYER_MAX_STATE / 2; i < LAYER_MAX_STATE; i++) {
                    s->amplitudes[i] *= expand;
                }
                float norm = 0.0f;
                for (u32 i = 0; i < LAYER_MAX_STATE; i++) norm += s->amplitudes[i] * s->amplitudes[i];
                norm = sqrtf(norm);
                if (norm > 1e-10f)
                    for (u32 i = 0; i < LAYER_MAX_STATE; i++) {
                        s->amplitudes[i] /= norm;
                        s->density_matrix_diag[i] = s->amplitudes[i] * s->amplitudes[i];
                    }
                s->von_neumann_entropy = layer_math_entropy(s->density_matrix_diag, LAYER_MAX_STATE);
                s->active_branches = LAYER_MAX_STATE;
                break;
            }

            default: break;
        }
    }

    /* Compute coherence = 1 - normalized entropy */
    float max_entropy = log2f((float)LAYER_MAX_STATE);
    if (max_entropy > 1e-10f) {
        s->coherence = 1.0f - (s->von_neumann_entropy / max_entropy);
    }
}
