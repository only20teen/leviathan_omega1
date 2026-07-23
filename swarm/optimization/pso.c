/*
 * LEVIATHAN — PSO (PARTICLE SWARM OPTIMIZATION)
 */

#include "../../include/leviathan.h"
#include "../../include/swarm.h"

void sw_pso_init(void) {
    memset(&g_swarm_pso, 0, sizeof(g_swarm_pso));
    g_swarm_pso.num_particles = (g_state.peer_count < 64) ? g_state.peer_count : 64;
    if (g_swarm_pso.num_particles == 0) g_swarm_pso.num_particles = 16;
    g_swarm_pso.dim = 8;
    g_swarm_pso.w = 0.7f;
    g_swarm_pso.c1 = 1.5f;
    g_swarm_pso.c2 = 1.5f;
    g_swarm_pso.max_iter = 500;
    {
        u32 i, j;
        for (i = 0; i < g_swarm_pso.num_particles; i++) {
            g_swarm_pso.particles[i].dim = g_swarm_pso.dim;
            g_swarm_pso.particles[i].pbest_score = -1e30f;
            g_swarm_pso.particles[i].reliability = 0.5f;
            for (j = 0; j < g_swarm_pso.dim; j++) {
                u8 r;
                lv_crypto_random(&r, 1);
                g_swarm_pso.particles[i].position[j] = r / 255.0f;
                g_swarm_pso.particles[i].velocity[j] = 0.0f;
                g_swarm_pso.particles[i].pbest[j] =
                    g_swarm_pso.particles[i].position[j];
            }
        }
        for (j = 0; j < g_swarm_pso.dim; j++)
            g_swarm_pso.gbest[j] = g_swarm_pso.particles[0].position[j];
        g_swarm_pso.gbest_score = -1e30f;
    }
}

void sw_pso_optimize(void) {
    u32 i, j;
    u8 r1, r2;

    if (g_swarm_pso.num_particles == 0) sw_pso_init();
    for (i = 0; i < g_swarm_pso.num_particles && i < g_state.peer_count; i++) {
        SwParticle *p = &g_swarm_pso.particles[i];
        /* update velocity */
        lv_crypto_random(&r1, 1);
        lv_crypto_random(&r2, 1);
        for (j = 0; j < p->dim; j++) {
            float cognitive = ((r1 / 255.0f) * g_swarm_pso.c1) *
                              (p->pbest[j] - p->position[j]);
            float social = ((r2 / 255.0f) * g_swarm_pso.c2) *
                           (g_swarm_pso.gbest[j] - p->position[j]);
            p->velocity[j] = g_swarm_pso.w * p->velocity[j] + cognitive + social;
            p->position[j] += p->velocity[j];
            if (p->position[j] > 1.0f) p->position[j] = 1.0f;
            if (p->position[j] < 0.0f) p->position[j] = 0.0f;
        }
        /* fitness = peer reliability */
        float fitness = g_state.peers[i].reliability;
        if (fitness > p->pbest_score) {
            p->pbest_score = fitness;
            for (j = 0; j < p->dim; j++)
                p->pbest[j] = p->position[j];
        }
        if (fitness > g_swarm_pso.gbest_score) {
            g_swarm_pso.gbest_score = fitness;
            for (j = 0; j < p->dim; j++)
                g_swarm_pso.gbest[j] = p->position[j];
        }
    }
    g_swarm_pso.iter++;
}
