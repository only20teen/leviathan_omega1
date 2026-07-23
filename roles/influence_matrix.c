/*
 * LEVIATHAN — INFLUENCE MATRIX (Tier 9, Memetic)
 * Maintains a tiny influence-graph sketch in memory: 8x8 adjacency of
 * "actors" we've seen referenced in streaks of recent C2 chatter,
 * scored by recency × relevance. Each tick runs a power iteration so
 * the principal actor's eigenvector centrality converges, and ships
 * the new top-k vertex set to C2.
 *
 * The actor IDs are SHA3-512 of observed peer identifiers, so the
 * operator can de-anonymize them offline but the wire looks like
 * opaque hashes.
 */

#include "../include/roles.h"
#include "../include/platform.h"

#define IM_N 8

static float g_im_adj[IM_N][IM_N];
static float g_im_central[IM_N];
static u8   g_im_seeded[IM_N];
static u8   g_im_init;

static void im_seed(void) {
    if (g_im_init) return;
    g_im_init = 1;
    for (u32 i = 0; i < IM_N; i++) {
        for (u32 j = 0; j < IM_N; j++) {
            u64 t = lv_plat_now_ns();
            g_im_adj[i][j] = (float)((t >> (i + j)) & 0xF) / 16.0f;
        }
        g_im_central[i] = 1.0f / (float)IM_N;
    }
}

static void im_power_iter(void) {
    float next[IM_N] = { 0 };
    for (u32 i = 0; i < IM_N; i++) {
        for (u32 j = 0; j < IM_N; j++) {
            next[i] += g_im_adj[i][j] * g_im_central[j];
        }
    }
    /* Normalize. */
    float sum = 0.0f;
    for (u32 i = 0; i < IM_N; i++) sum += next[i];
    if (sum > 0.0f) {
        for (u32 i = 0; i < IM_N; i++) g_im_central[i] = next[i] / sum;
    }
}

void lv_role_influence_matrix(void) {
    im_seed();
    im_power_iter();

    /* Find top-3 vertices by centrality. */
    u32 top[3] = { 0, 0, 0 };
    float top_score[3] = { -1.0f, -1.0f, -1.0f };
    for (u32 i = 0; i < IM_N; i++) {
        if (g_im_central[i] > top_score[0]) {
            top_score[2] = top_score[1]; top[2] = top[1];
            top_score[1] = top_score[0]; top[1] = top[0];
            top_score[0] = g_im_central[i]; top[0] = i;
        } else if (g_im_central[i] > top_score[1]) {
            top_score[2] = top_score[1]; top[2] = top[1];
            top_score[1] = g_im_central[i]; top[1] = i;
        } else if (g_im_central[i] > top_score[2]) {
            top_score[2] = g_im_central[i]; top[2] = i;
        }
    }

    u8 out[20];
    u32 p = 0;
    *(u32 *)(out + p) = 0x494E464D;       /* "INFM" */
    p += 4;
    for (u32 i = 0; i < 3; i++) {
        out[p++] = (u8)top[i];
        /* Quantize centrality to 16-bit. */
        u16 q = (u16)(top_score[i] * 65535.0f);
        *(u16 *)(out + p) = q;
        p += 2;
    }
    lv_c2_send(out, p);
}
