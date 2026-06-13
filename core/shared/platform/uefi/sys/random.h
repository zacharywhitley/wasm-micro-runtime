/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _SYS_RANDOM_H
#define _SYS_RANDOM_H

/* This is a wrapper sys/random.h for UEFI platform */
#include "../platform_internal.h"

/* getrandom flags */
#define GRND_NONBLOCK 0x0001
#define GRND_RANDOM   0x0002

/* getrandom stub for UEFI */
static inline ssize_t getrandom(void *buf, size_t buflen, unsigned int flags) {
    (void)flags;
    /* UEFI doesn't have getrandom - use arc4random_buf which we stubbed earlier */
    /* A real implementation would use UEFI's RNG protocol */
    if (buf && buflen > 0) {
        arc4random_buf(buf, buflen);
        return (ssize_t)buflen;
    }
    return -1;
}

#endif /* _SYS_RANDOM_H */
