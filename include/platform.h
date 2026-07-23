/*
 * LEVIATHAN — PLATFORM ABSTRACTION (HAL)
 *
 * Cross-platform surface for the things core/ code used to call Windows APIs
 * for: sleep, monotonic clock, RNG, timing, sockets. Win32 lives under
 * platform/win32.c, Linux/macOS under platform/linux.c. CMake picks one via
 * LV_PLATFORM.
 *
 * This is the seam that makes "cross-platform" a real claim instead of a
 * README lie.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include "leviathan.h"

void     lv_plat_init(void);
void     lv_plat_sleep_ms(u32 ms);
u64      lv_plat_now_ms(void);
u64      lv_plat_now_ns(void);
int      lv_plat_random(void *buf, u32 len);   /* 0 on success */

/* socket helpers — tiny surface, transport layer uses these */
typedef struct lv_socket_t lv_socket_t;
int      lv_plat_sock_open(lv_socket_t **out, const char *host, u16 port);
int      lv_plat_sock_send(lv_socket_t *s, const void *buf, u32 len);
int      lv_plat_sock_recv(lv_socket_t *s, void *buf, u32 len);
void     lv_plat_sock_close(lv_socket_t *s);

#endif /* PLATFORM_H */
