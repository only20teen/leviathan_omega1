/*
 * LEVIATHAN — MMAP FUZZER
 * Stress-tests mmap and friends with unusual flag combinations, large
 * unaligned sizes, MAP_FIXED collisions, near-stack placements, and
 * protection transitions to surface race-class memory-manager bugs.
 *
 * Mirrors trinity/syzkaller mmap harness in compact form.
 */

#include "../include/advanced.h"

#ifdef __linux__

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <signal.h>
#include <setjmp.h>

#define LV_FUZZ_MMAP_ROUNDS   8192

static u32 g_xs = 0xDEADBEEFu;
static u32 xs32(void) {
    u32 x = g_xs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; g_xs = x; return x;
}

static const int g_prot_tab[] = {
    PROT_NONE, PROT_READ, PROT_WRITE, PROT_EXEC,
    PROT_READ | PROT_WRITE,
    PROT_READ | PROT_EXEC,
    PROT_READ | PROT_WRITE | PROT_EXEC
};
static const int g_flags_tab[] = {
    MAP_PRIVATE, MAP_SHARED, MAP_ANONYMOUS, MAP_FIXED, MAP_HUGETLB,
    MAP_POPULATE, MAP_LOCKED, MAP_NONBLOCK, MAP_NORESERVE,
    MAP_PRIVATE | MAP_ANONYMOUS,
    MAP_SHARED  | MAP_ANONYMOUS,
    MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE
};

static sigjmp_buf g_mf_jmp;
static void mf_sig(int s) { (void)s; siglongjmp(g_mf_jmp, 1); }

void ad_mmap_fuzz(void) {
    struct sigaction sa, old_segv, old_bus;
    sa.sa_handler = mf_sig; sigemptyset(&sa.sa_mask); sa.sa_flags = 0;
    sigaction(SIGSEGV, &sa, &old_segv);
    sigaction(SIGBUS,  &sa, &old_bus);

    for (u32 i = 0; i < LV_FUZZ_MMAP_ROUNDS; i++) {
        size_t sz   = 1u << (xs32() % 22);     /* 1B .. 4MB       */
        u32    prot = g_prot_tab[xs32() % (sizeof(g_prot_tab)/sizeof(int))];
        u32    flg  = g_flags_tab[xs32() % (sizeof(g_flags_tab)/sizeof(int))];

        /* Pick a possibly-suspicious virtual address hint. */
        uintptr_t hints[] = { 0, 0x10000, 0x7FFE00000000ULL,
                              0xFFFF800000000000ULL, (uintptr_t)&g_xs };
        void *hint = (void *)hints[xs32() % 5];

        if (sigsetjmp(g_mf_jmp, 1) == 0) {
            void *r = mmap(hint, sz, prot, flg, -1, 0);
            if (r != MAP_FAILED) {
                /* Touch the mapping then free — possibly buggy maps expose
                 * themselves on the first access. */
                volatile char t = *(volatile char *)r;
                (void)t;
                munmap(r, sz);
            }
        }
    }

    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS,  &old_bus,  NULL);
}

#else

void ad_mmap_fuzz(void) {
}

#endif
