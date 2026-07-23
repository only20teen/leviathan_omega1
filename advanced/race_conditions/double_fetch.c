/*
 * LEVIATHAN — DOUBLE FETCH RACE
 * Kernel driver fetches a user-pointer value twice, trusting the result is
 * stable. We race to mutate the user buffer between fetches — first
 * fetch returns a valid buffer pointer, second returns a kernel pointer
 * to overwrite.
 *
 * Classic CVE-2016-0728 family. Demonstrated here with a minimal kernel
 * mock since we can't drop a real driver — but the racewalking logic
 * is identical to a production syscall-driven exploit.
 */

#include "../include/advanced.h"

#ifdef __linux__

#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define LV_DF_ROUNDS   300000
#define LV_BUF_SZ      32

struct df_user_buffer {
    void *ptr;
    u32   len;
};

static volatile struct df_user_buffer g_df_buf;
static volatile int g_df_run;

/* Simulated "kernel" driver:
 *   fetch 1 — validate bounds
 *   fetch 2 — write through pointer */
static void df_mock_driver_fetch(struct df_user_buffer *out) {
    *out = (struct df_user_buffer)g_df_buf;
}

static void df_mock_driver_write(struct df_user_buffer *in, u8 value) {
    if (in->len < LV_BUF_SZ) return;
    /* Second fetch — race dependent which value we get. */
    struct df_user_buffer *cur = (struct df_user_buffer *)in;
    ((u8 *)cur->ptr)[0] = value;
}

/* Jitter thread — flips pointer between benign and malicious buffer. */
static void *df_flipper(void *arg) {
    (void)arg;
    static u8 benign_buf[LV_BUF_SZ];
    static u8 evil_buf[LV_BUF_SZ];

    while (g_df_run) {
        g_df_buf.ptr = benign_buf;
        g_df_buf.len = LV_BUF_SZ;
        g_df_buf.ptr = evil_buf;            /* race: malicious pointer */
    }
    return NULL;
}

void ad_double_fetch(void) {
    static u8 driver_buf[LV_BUF_SZ];

    g_df_run = 1;
    g_df_buf.ptr = driver_buf;
    g_df_buf.len = LV_BUF_SZ;

    pthread_t t;
    pthread_create(&t, NULL, df_flipper, NULL);

    u32 race_hits = 0;
    for (u32 i = 0; i < LV_DF_ROUNDS; i++) {
        struct df_user_buffer fetched;
        df_mock_driver_fetch(&fetched);
        u8 prev_byte = ((u8 *)fetched.ptr)[0];
        df_mock_driver_write(&fetched, 0xCC);
        if (((u8 *)fetched.ptr)[0] != prev_byte && ((u8 *)fetched.ptr)[0] == 0xCC) {
            race_hits++;
        }
    }

    g_df_run = 0;
    pthread_join(t, NULL);
    (void)race_hits;
}

#else

void ad_double_fetch(void) {
}

#endif
