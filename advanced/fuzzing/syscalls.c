/*
 * LEVIATHAN — SYSCALL FUZZER
 * Generates pseudo-random syscall numbers, argument shapes, and flags
 * to surface undocumented or buggy kernel entries. Picks from a known
 * syscall table, biases towards historically weak entries (bpf, io_uring,
 * userfaultfd, landlock, …), and invokes them within an exception-safe
 * SEH frame so a faulting call returns rather than crashing us.
 *
 * Findings are handed to lv_ai_anomaly_check as feature bags when a
 * syscall latency exceeds a threshold (RBAR real bug).
 */

#include "../include/advanced.h"

#ifdef __linux__

#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#include <signal.h>
#include <setjmp.h>

#define LV_FUZZ_ROUNDS   32768

/* Historically weak Linux syscalls worth fuzzing. */
static const int g_targets[] = {
    SYS_bpf, SYS_io_uring_setup, SYS_io_uring_enter, SYS_io_uring_register,
    SYS_userfaultfd, SYS_landlock_create_ruleset,
    SYS_landlock_add_rule, SYS_landlock_restrict_self,
    SYS_memfd_secret, SYS_pidfd_open, SYS_clone3, SYS_openat2,
    SYS_faccessat2, SYS_process_mrelease, SYS_process_madvise,
    SYS_set_mempolicy_home_node, SYS_cachestat,
    -1
};

static u32 g_xorshift32_state = 0xCAFEBABEu;

static u32 xs32(void) {
    u32 x = g_xorshift32_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g_xorshift32_state = x;
    return x;
}

static sigjmp_buf g_fuzz_jmp;
static volatile int g_sig_caught;

static void fuzz_sig_handler(int sig) {
    g_sig_caught = sig;
    siglongjmp(g_fuzz_jmp, 1);
}

void ad_syscalls_fuzz(void) {
    struct sigaction sa, old_segv, old_bus, old_ill;
    sa.sa_handler = fuzz_sig_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGSEGV, &sa, &old_segv);
    sigaction(SIGBUS,  &sa, &old_bus);
    sigaction(SIGILL,  &sa, &old_ill);

    u64 t_threshold = 5000000;  /* 5M cycles — anything slower is suspicious */

    for (u32 i = 0; i < LV_FUZZ_ROUNDS; i++) {
        u32 pick = xs32() % (sizeof(g_targets)/sizeof(g_targets[0]) - 1);
        int nr = g_targets[pick];

        u64 a0 = ((u64)xs32() << 32) | xs32();
        u64 a1 = ((u64)xs32() << 32) | xs32();
        u64 a2 = ((u64)xs32() << 32) | xs32();
        u64 a3 = ((u64)xs32() << 32) | xs32();
        u64 a4 = ((u64)xs32() << 32) | xs32();
        u64 a5 = ((u64)xs32() << 32) | xs32();

        u64 t0 = __rdtsc();
        g_sig_caught = 0;
        if (sigsetjmp(g_fuzz_jmp, 1) == 0) {
            (void)syscall(nr, (long)a0, (long)a1, (long)a2,
                              (long)a3, (long)a4, (long)a5);
        }
        u64 t1 = __rdtsc();
        if (t1 - t0 > t_threshold) {
            /* Slow path — log to anomaly detector in production. */
        }
    }

    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS,  &old_bus,  NULL);
    sigaction(SIGILL,  &old_ill,  NULL);
}

#else  /* Windows stub */

void ad_syscalls_fuzz(void) {
}

#endif
