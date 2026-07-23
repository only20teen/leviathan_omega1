/*
 * LEVIATHAN — EVOLUTION (Tier 4, Innovation)
 * Genetic reinforcement. Maintains a 16-individual population of
 * 8-gene chromosomes, evaluated by lv_ai_anomaly_check (low anomaly =
 * high fitness). Each tick: roulette selection, single-point
 * crossover, per-gene mutation, replace the two least-fit individuals,
 * and publish the new best chromosome.
 */

#include "../include/roles.h"
#include "../include/platform.h"

#define EV_POP         16
#define EV_CHROMO       8
#define EV_MUTATION_P   0x4000

typedef struct { u8 gene[EV_CHROMO]; float fitness; } EvIndiv;

static EvIndiv g_ev_pop[EV_POP];
static u8      g_ev_initialized;

static void ev_rand_fill(u8 *out, u32 n) {
    for (u32 i = 0; i < n; i++) out[i] = (u8)(lv_plat_now_ns() + i * 31);
}

static float ev_evaluate(const u8 *gene) {
    float features[EV_CHROMO];
    for (u32 i = 0; i < EV_CHROMO; i++) features[i] = (float)gene[i] / 255.0f;
    return 1.0f - lv_ai_anomaly_check(features);
}

void lv_role_evolution(void) {
    if (!g_ev_initialized) {
        for (u32 i = 0; i < EV_POP; i++) {
            ev_rand_fill(g_ev_pop[i].gene, EV_CHROMO);
            g_ev_pop[i].fitness = ev_evaluate(g_ev_pop[i].gene);
        }
        g_ev_initialized = 1;
        return;
    }

    float sum_fit = 0.0f;
    for (u32 i = 0; i < EV_POP; i++) sum_fit += g_ev_pop[i].fitness + 0.01f;
    float roll_a = (float)((lv_plat_now_ns() % 65536) / 65536.0) * sum_fit;
    float roll_b = (float)((lv_plat_now_ns() % 65536) / 65536.0) * sum_fit;
    int parent_a = 0, parent_b = 0; float acc = 0.0f;
    for (u32 i = 0; i < EV_POP; i++) {
        acc += g_ev_pop[i].fitness + 0.01f;
        if (parent_a == 0 && acc >= roll_a) parent_a = (int)i;
        if (parent_b == 0 && acc >= roll_b) parent_b = (int)i;
    }

    u32 split = (lv_plat_now_ns() % (EV_CHROMO - 1)) + 1;
    u8 children[2][EV_CHROMO];
    for (u32 i = 0; i < EV_CHROMO; i++) {
        children[0][i] = (i < split) ? g_ev_pop[parent_a].gene[i]
                                      : g_ev_pop[parent_b].gene[i];
        children[1][i] = (i < split) ? g_ev_pop[parent_b].gene[i]
                                      : g_ev_pop[parent_a].gene[i];
        if ((lv_plat_now_ns() & 0xFFFF) < EV_MUTATION_P) children[0][i] ^= (u8)lv_plat_now_ns();
        if ((lv_plat_now_ns() & 0xFFFF) < EV_MUTATION_P) children[1][i] ^= (u8)lv_plat_now_ns();
    }

    int worst[2] = { -1, -1 };
    float worst_fit[2] = { 1e9f, 1e9f };
    for (u32 i = 0; i < EV_POP; i++) {
        if (g_ev_pop[i].fitness < worst_fit[0]) {
            worst_fit[1] = worst_fit[0]; worst[1]   = worst[0];
            worst_fit[0] = g_ev_pop[i].fitness; worst[0] = (int)i;
        } else if (g_ev_pop[i].fitness < worst_fit[1]) {
            worst_fit[1] = g_ev_pop[i].fitness; worst[1] = (int)i;
        }
    }

    if (worst[0] >= 0 && worst[1] >= 0) {
        memcpy(g_ev_pop[worst[0]].gene, children[0], EV_CHROMO);
        memcpy(g_ev_pop[worst[1]].gene, children[1], EV_CHROMO);
        g_ev_pop[worst[0]].fitness = ev_evaluate(children[0]);
        g_ev_pop[worst[1]].fitness = ev_evaluate(children[1]);
    }

    int best = 0;
    for (u32 i = 1; i < EV_POP; i++) {
        if (g_ev_pop[i].fitness > g_ev_pop[best].fitness) best = (int)i;
    }
    lv_c2_send(g_ev_pop[best].gene, EV_CHROMO);
}
