/*
 * hdhomerun_os_aros.h - AROS OS abstraction header
 *
 * Based on libhdhomerun hdhomerun_os_posix.h,
 * Copyright (C) 2006-2017 Silicondust USA Inc. <www.silicondust.com>.
 *
 * Copyright (C) 2026, The AROS Development Team.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 */

#ifndef HDHOMERUN_OS_AROS_H
#define HDHOMERUN_OS_AROS_H

#ifdef AROS_BUILD

/* Standard C library */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <time.h>

/* API export macro (empty for AROS) */
#define LIBHDHOMERUN_API

/* AROS system headers */
#include <exec/types.h>
#include <exec/semaphores.h>
#include <proto/exec.h>

/* Network headers */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <net/if.h>

/* AROS bsdsocket compatibility shims (IPv4 only - no IPv6 in current AROS stack) */
extern int inet_pton(int af, const char *src, void *dst);
extern const char *inet_ntop(int af, const void *src, char *dst, socklen_t size);
extern unsigned int if_nametoindex(const char *ifname);
extern int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **res);
extern void freeaddrinfo(struct addrinfo *res);

/* Threading types - use AROS semaphores */
typedef struct SignalSemaphore thread_mutex_t;

typedef struct {
    volatile bool signaled;
    struct SignalSemaphore lock;
} thread_cond_t;

typedef APTR thread_task_t;
typedef void (*thread_task_func_t)(void *arg);

#define LIBHDHOMERUN_PACKED(x) x __attribute__((packed))

#ifndef alignas
#define alignas(n) __attribute__((aligned(n)))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Random number generation */
extern LIBHDHOMERUN_API void random_getbytes(uint8_t *out, size_t length);
extern LIBHDHOMERUN_API uint32_t random_get32(void);

/* Time functions */
extern LIBHDHOMERUN_API uint64_t getcurrenttime(void);
extern LIBHDHOMERUN_API uint64_t timer_get_hires_ticks(void);
extern LIBHDHOMERUN_API uint64_t timer_get_hires_frequency(void);
extern LIBHDHOMERUN_API void msleep_approx(uint64_t ms);
extern LIBHDHOMERUN_API void msleep_minimum(uint64_t ms);

/* Threading */
extern LIBHDHOMERUN_API bool thread_task_create(thread_task_t *tid, thread_task_func_t func, void *arg);
extern LIBHDHOMERUN_API void thread_task_join(thread_task_t tid);

extern LIBHDHOMERUN_API void thread_mutex_init(thread_mutex_t *mutex);
extern LIBHDHOMERUN_API void thread_mutex_dispose(thread_mutex_t *mutex);
extern LIBHDHOMERUN_API void thread_mutex_lock(thread_mutex_t *mutex);
extern LIBHDHOMERUN_API void thread_mutex_unlock(thread_mutex_t *mutex);

extern LIBHDHOMERUN_API void thread_cond_init(thread_cond_t *cond);
extern LIBHDHOMERUN_API void thread_cond_dispose(thread_cond_t *cond);
extern LIBHDHOMERUN_API void thread_cond_signal(thread_cond_t *cond);
extern LIBHDHOMERUN_API void thread_cond_wait(thread_cond_t *cond);
extern LIBHDHOMERUN_API bool thread_cond_wait_with_timeout(thread_cond_t *cond, uint64_t max_wait_time);

/* String formatting */
extern LIBHDHOMERUN_API bool hdhomerun_vsprintf(char *buffer, char *end, const char *fmt, va_list ap);
extern LIBHDHOMERUN_API bool hdhomerun_sprintf(char *buffer, char *end, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* AROS_BUILD */

#endif /* HDHOMERUN_OS_AROS_H */
