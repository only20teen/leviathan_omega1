/*
 * LEVIATHAN — IOCTL FUZZER
 * Discovers and exercises device /dev/* driver ioctls with pseudo-random
 * request codes and buffer shapes. Many char-device drivers accept an input
 * buffer whose layout they cast directly to an internal struct; holding a
 * disciplined fuzzer against their fd exposes UAFs / OOB writes.
 */

#include "../include/advanced.h"

#ifdef __linux__

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <setjmp.h>

#define LV_FUZZ_IOCTL_ROUNDS 16384
#define LV_IOCTL_BUFSZ       4096

static u32 g_xs = 0xBAADF00Du;
static u32 xs32(void) {
    u32 x = g_xs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; g_xs = x; return x;
}

static const char *g_targets[] = {
    "/dev/mem", "/dev/kmem", "/dev/port",
    "/dev/video0", "/dev/video1",
    "/dev/snd/controlC0", "/dev/snd/hwC0D0",
    "/dev/fb0", "/dev/dri/card0", "/dev/dri/renderD128",
    "/dev/input/event0", "/dev/input/event1",
    "/dev/usbmon0", "/dev/sg0",
    "/dev/net/tun", "/dev/ppp", "/dev/amdgpu",
    NULL
};

static u8 g_buf[LV_IOCTL_BUFSZ];

static sigjmp_buf g_if_jmp;
static void iff_sig(int s) { (void)s; siglongjmp(g_if_jmp, 1); }

void ad_ioctl_fuzz(void) {
    struct sigaction sa, old_segv, old_bus, old_ill;
    sa.sa_handler = iff_sig; sigemptyset(&sa.sa_mask); sa.sa_flags = 0;
    sigaction(SIGSEGV, &sa, &old_segv);
    sigaction(SIGBUS,  &sa, &old_bus);
    sigaction(SIGILL,  &sa, &old_ill);

    u32 target_idx = xs32() % 18;
    const char *path = g_targets[target_idx];
    int fd = open(path, O_RDWR);
    if (fd < 0) fd = open(path, O_RDONLY);
    if (fd < 0) {
        /* Fall back to whatever opens. */
        for (const char **p = g_targets; *p; p++) {
            fd = open(*p, O_RDWR);
            if (fd >= 0) { path = *p; break; }
            fd = open(*p, O_RDONLY);
            if (fd >= 0) { path = *p; break; }
        }
    }
    if (fd < 0) {
        sigaction(SIGSEGV, &old_segv, NULL);
        sigaction(SIGBUS,  &old_bus,  NULL);
        sigaction(SIGILL,  &old_ill,  NULL);
        return;
    }

    for (u32 i = 0; i < LV_FUZZ_IOCTL_ROUNDS; i++) {
        unsigned long req = xs32() | ((unsigned long)xs32() << 16);
        /* Bias request codes toward the magic-number ranges that Linux uses
         * (IOC_{RD,WR,NONE} macros), to find valid handlers more often. */
        if (xs32() & 1) {
            req  = 0xAE00 | (xs32() & 0xFF);    /* Android private range */
        } else if (xs32() & 1) {
            req  = 0x40045400u | (xs32() & 0xFF);  /* common Linux base */
        }

        u32 blen = (xs32() % LV_IOCTL_BUFSZ) + 1;
        for (u32 j = 0; j < blen; j++) g_buf[j] = (u8)xs32();

        if (sigsetjmp(g_if_jmp, 1) == 0) {
            (void)ioctl(fd, req, g_buf);
        }
    }

    close(fd);

    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS,  &old_bus,  NULL);
    sigaction(SIGILL,  &old_ill,  NULL);
}

#else

void ad_ioctl_fuzz(void) {
}

#endif
