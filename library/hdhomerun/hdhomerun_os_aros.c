/*
 * hdhomerun_os_aros.c - AROS OS abstraction layer
 *
 * Implements time, random, threading, and utility functions for AROS
 *
 * Based on libhdhomerun hdhomerun_os_posix.c,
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

/* Don't include external libhdhomerun headers - they pull in POSIX */
#define _HDHOMERUN_OS_H_
#define _HDHOMERUN_SOCK_H_

#include "hdhomerun_os_aros.h"

#ifdef AROS_BUILD

#include <stdio.h>
#include <proto/timer.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <devices/timer.h>
#include <dos/dos.h>

struct Device *TimerBase = NULL;

static struct timerequest TimerIO;

/*
 * timer.device is opened once for the library; the request is only a
 * template, each sleep runs on a port of the calling task.
 */
BOOL hdhomerun_os_init(void)
{
    if (OpenDevice("timer.device", UNIT_MICROHZ, (struct IORequest *)&TimerIO, 0) != 0)
        return FALSE;

    TimerBase = TimerIO.tr_node.io_Device;
    return TRUE;
}

void hdhomerun_os_exit(void)
{
    if (TimerBase) {
        CloseDevice((struct IORequest *)&TimerIO);
        TimerBase = NULL;
    }
}

/* Get current time in milliseconds */
uint64_t getcurrenttime(void)
{
    struct timeval tv;

    GetSysTime(&tv);

    return ((uint64_t)tv.tv_secs * 1000) + (tv.tv_micro / 1000);
}

/* High resolution timer ticks (microseconds) */
uint64_t timer_get_hires_ticks(void)
{
    struct timeval tv;

    GetSysTime(&tv);

    return ((uint64_t)tv.tv_secs * 1000000) + tv.tv_micro;
}

/* High resolution timer frequency (1 MHz = microseconds) */
uint64_t timer_get_hires_frequency(void)
{
    return 1000000;
}

/* Sleep for approximately N milliseconds */
void msleep_approx(uint64_t ms)
{
    struct timerequest tr;
    struct MsgPort *port;

    if (ms == 0)
        return;

    port = CreateMsgPort();
    if (!port)
        return;

    tr = TimerIO;
    tr.tr_node.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
    tr.tr_node.io_Message.mn_ReplyPort = port;
    tr.tr_node.io_Message.mn_Length = sizeof(tr);
    tr.tr_node.io_Command = TR_ADDREQUEST;
    tr.tr_time.tv_secs = (ULONG)(ms / 1000);
    tr.tr_time.tv_micro = (ULONG)((ms % 1000) * 1000);
    DoIO((struct IORequest *)&tr);

    DeleteMsgPort(port);
}

/* Sleep for at least N milliseconds (guaranteed minimum) */
void msleep_minimum(uint64_t ms)
{
    uint64_t stop_time = getcurrenttime() + ms;

    while (1) {
        uint64_t current_time = getcurrenttime();
        if (current_time >= stop_time)
            return;

        msleep_approx(stop_time - current_time);
    }
}

/* Random number generation using AROS random functions */
void random_getbytes(uint8_t *out, size_t length)
{
    /* Use simple pseudo-random based on system time and address space randomness */
    static uint32_t seed = 0;
    
    if (seed == 0) {
        struct timeval tv;

        GetSysTime(&tv);
        seed = tv.tv_secs ^ tv.tv_micro ^ ((uint32_t)(IPTR)out);
        if (seed == 0)
            seed = 0x12345678;
    }

    /* Simple LCG random number generator */
    for (size_t i = 0; i < length; i++) {
        seed = (seed * 1103515245 + 12345) & 0x7fffffff;
        out[i] = (uint8_t)(seed >> 16);
    }
}

uint32_t random_get32(void)
{
    uint32_t result;
    random_getbytes((uint8_t *)&result, 4);
    return result;
}

/* Threading support - AROS uses processes, not pthreads */
/* For now, we'll stub these out - discovery doesn't require threading */

bool thread_task_create(thread_task_t *tid, thread_task_func_t func, void *arg)
{
    /* TODO: Implement using CreateNewProc() if needed */
    return false;
}

void thread_task_join(thread_task_t tid)
{
    /* TODO */
}

void thread_mutex_init(thread_mutex_t *mutex)
{
    InitSemaphore((struct SignalSemaphore *)mutex);
}

void thread_mutex_dispose(thread_mutex_t *mutex)
{
    /* Nothing to do */
}

void thread_mutex_lock(thread_mutex_t *mutex)
{
    ObtainSemaphore((struct SignalSemaphore *)mutex);
}

void thread_mutex_unlock(thread_mutex_t *mutex)
{
    ReleaseSemaphore((struct SignalSemaphore *)mutex);
}

void thread_cond_init(thread_cond_t *cond)
{
    /* TODO */
}

void thread_cond_dispose(thread_cond_t *cond)
{
    /* TODO */
}

void thread_cond_signal(thread_cond_t *cond)
{
    /* TODO */
}

void thread_cond_wait(thread_cond_t *cond)
{
    /* TODO */
}

bool thread_cond_wait_with_timeout(thread_cond_t *cond, uint64_t max_wait_time)
{
    /* TODO */
    return false;
}

/* String formatting functions */
bool hdhomerun_vsprintf(char *buffer, char *end, const char *fmt, va_list ap)
{
    if (buffer >= end)
        return false;

    int length = vsnprintf(buffer, end - buffer - 1, fmt, ap);
    if (length < 0) {
        *buffer = 0;
        return false;
    }

    if (buffer + length + 1 > end) {
        *(end - 1) = 0;
        return false;
    }

    return true;
}

bool hdhomerun_sprintf(char *buffer, char *end, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bool result = hdhomerun_vsprintf(buffer, end, fmt, ap);
    va_end(ap);
    return result;
}

#endif /* AROS_BUILD */
