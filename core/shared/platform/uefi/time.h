/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_TIME_H
#define _UEFI_TIME_H

/* This is a wrapper time.h for UEFI platform */
#include "platform_internal.h"

/* Time types */
typedef long time_t;
typedef int clockid_t;

/* struct timespec should be defined here, not in pthread.h */
struct timespec {
    time_t tv_sec;   /* seconds */
    long tv_nsec;    /* nanoseconds */
};

/* Clock IDs */
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
#define CLOCK_THREAD_CPUTIME_ID 3

/* Timer flags for clock_nanosleep and timer_settime */
#define TIMER_ABSTIME 1

/* clock_gettime stub for UEFI */
static inline int clock_gettime(clockid_t clk_id, struct timespec *tp) {
    (void)clk_id;
    if (tp) {
        /* Return a simple time value based on UEFI timer */
        UINT64 time_us = uefi_get_time_us();
        tp->tv_sec = (time_t)(time_us / 1000000);
        tp->tv_nsec = (long)((time_us % 1000000) * 1000);
    }
    return 0;
}

#endif /* _UEFI_TIME_H */
