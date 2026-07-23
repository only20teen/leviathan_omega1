/*
 * LEVIATHAN — LINUX PLATFORM IMPLEMENTATION
 */
#ifndef _WIN32

#include "leviathan.h"
#include "platform.h"

#include <time.h>
#include <unistd.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <errno.h>
#include <string.h>

struct lv_socket_t {
    int fd;
};

void lv_plat_init(void) {
    /* nothing platform-specific needed on linux; RNG handled per-call */
}

void lv_plat_sleep_ms(u32 ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

u64 lv_plat_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000ULL + (u64)ts.tv_nsec / 1000000ULL;
}

u64 lv_plat_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000000000ULL + (u64)ts.tv_nsec;
}

int lv_plat_random(void *buf, u32 len) {
    if (!buf || !len) return 0;
    /* getrandom blocks until entropy is ready, which is what we want */
    if (getrandom(buf, len, 0) == (ssize_t)len) return 0;
    /* fallback for older kernels */
    FILE *ur = fopen("/dev/urandom", "rb");
    if (ur) {
        size_t r = fread(buf, 1, len, ur);
        fclose(ur);
        return r == len ? 0 : -1;
    }
    return -1;
}

int lv_plat_sock_open(lv_socket_t **out, const char *host, u16 port) {
    if (!out) return -1;
    *out = NULL;

    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portstr[16];
    snprintf(portstr, sizeof portstr, "%u", port);
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return -1;

    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) { freeaddrinfo(res); return -1; }
    if (connect(fd, res->ai_addr, res->ai_addrlen) != 0) {
        close(fd); freeaddrinfo(res); return -1;
    }
    freeaddrinfo(res);

    lv_socket_t *s = (lv_socket_t *)calloc(1, sizeof *s);
    if (!s) { close(fd); return -1; }
    s->fd = fd;
    *out = s;
    return 0;
}

int lv_plat_sock_send(lv_socket_t *s, const void *buf, u32 len) {
    if (!s || s->fd < 0) return -1;
    ssize_t n = send(s->fd, buf, len, 0);
    return n == (ssize_t)len ? 0 : -1;
}

int lv_plat_sock_recv(lv_socket_t *s, void *buf, u32 len) {
    if (!s || s->fd < 0) return -1;
    ssize_t n = recv(s->fd, buf, len, 0);
    return n > 0 ? (int)n : -1;
}

void lv_plat_sock_close(lv_socket_t *s) {
    if (!s) return;
    if (s->fd >= 0) close(s->fd);
    free(s);
}

#endif /* _WIN32 */
