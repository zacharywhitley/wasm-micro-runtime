/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_STDLIB_H
#define _UEFI_STDLIB_H

/* This is a wrapper stdlib.h for UEFI platform */
#include "platform_internal.h"

/* Absolute value */
static inline int abs(int n) {
    return n < 0 ? -n : n;
}

static inline long labs(long n) {
    return n < 0 ? -n : n;
}

static inline long long llabs(long long n) {
    return n < 0 ? -n : n;
}

/* Exit (not really implemented in UEFI) */
static inline void exit(int status) {
    (void)status;
    /* UEFI applications cannot really exit, they return to firmware */
}

static inline void abort(void) {
    /* Hang the system */
    while (1);
}

/* String to integer conversion - basic implementations */
static inline int atoi(const char *nptr) {
    int result = 0;
    int sign = 1;
    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') nptr++;
    while (*nptr >= '0' && *nptr <= '9') {
        result = result * 10 + (*nptr - '0');
        nptr++;
    }
    return sign * result;
}

static inline long atol(const char *nptr) {
    return (long)atoi(nptr);
}

static inline long long atoll(const char *nptr) {
    return (long long)atoi(nptr);
}

static inline long strtol(const char *nptr, char **endptr, int base) {
    long result = 0;
    int sign = 1;
    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') nptr++;

    if (base == 0) {
        base = 10;
        if (*nptr == '0') {
            nptr++;
            if (*nptr == 'x' || *nptr == 'X') { base = 16; nptr++; }
            else base = 8;
        }
    }

    while (*nptr) {
        int digit;
        if (*nptr >= '0' && *nptr <= '9') digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z') digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z') digit = *nptr - 'A' + 10;
        else break;

        if (digit >= base) break;
        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char *)nptr;
    return sign * result;
}

static inline unsigned long strtoul(const char *nptr, char **endptr, int base) {
    return (unsigned long)strtol(nptr, endptr, base);
}

static inline long long strtoll(const char *nptr, char **endptr, int base) {
    return (long long)strtol(nptr, endptr, base);
}

static inline unsigned long long strtoull(const char *nptr, char **endptr, int base) {
    return (unsigned long long)strtol(nptr, endptr, base);
}

/* snprintf and sprintf - simplified implementations using UEFI functions */
int snprintf(char *str, size_t size, const char *format, ...);
int sprintf(char *str, const char *format, ...);

#endif /* _UEFI_STDLIB_H */
