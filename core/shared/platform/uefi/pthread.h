/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_PTHREAD_H
#define _UEFI_PTHREAD_H

/* This is a stub pthread.h for UEFI platform */
#include "platform_internal.h"
#include "errno.h"
#include "time.h"

/* UEFI doesn't have real threading, so these are stubs */
typedef struct {
    int dummy;
} pthread_mutex_t;

typedef struct {
    int dummy;
} pthread_cond_t;

typedef struct {
    int dummy;
} pthread_mutexattr_t;

typedef struct {
    int dummy;
} pthread_condattr_t;

typedef UINT64 pthread_t;

/* Mutex functions - stubs for single-threaded UEFI */
static inline int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr) {
    (void)mutex;
    (void)attr;
    return 0;
}

static inline int pthread_mutex_destroy(pthread_mutex_t *mutex) {
    (void)mutex;
    return 0;
}

static inline int pthread_mutex_lock(pthread_mutex_t *mutex) {
    (void)mutex;
    return 0;
}

static inline int pthread_mutex_unlock(pthread_mutex_t *mutex) {
    (void)mutex;
    return 0;
}

static inline int pthread_mutex_trylock(pthread_mutex_t *mutex) {
    (void)mutex;
    return 0;
}

/* Condition variable functions - stubs */
static inline int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr) {
    (void)cond;
    (void)attr;
    return 0;
}

static inline int pthread_cond_destroy(pthread_cond_t *cond) {
    (void)cond;
    return 0;
}

static inline int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex) {
    (void)cond;
    (void)mutex;
    /* In single-threaded UEFI, this would hang forever */
    /* Return ENOSYS to indicate not supported */
    return ENOSYS;
}

static inline int pthread_cond_signal(pthread_cond_t *cond) {
    (void)cond;
    return 0;
}

static inline int pthread_cond_broadcast(pthread_cond_t *cond) {
    (void)cond;
    return 0;
}

/* pthread_cond_timedwait - stub that returns timeout immediately */
static inline int pthread_cond_timedwait(pthread_cond_t *cond, pthread_mutex_t *mutex, const struct timespec *abstime) {
    (void)cond;
    (void)mutex;
    (void)abstime;
    /* In single-threaded UEFI, this would hang forever */
    /* Return ETIMEDOUT immediately to simulate timeout */
    return ETIMEDOUT;
}

/* pthread_cond_timedwait_relative_np - macOS-specific function, also stub */
static inline int pthread_cond_timedwait_relative_np(pthread_cond_t *cond, pthread_mutex_t *mutex, const struct timespec *reltime) {
    (void)cond;
    (void)mutex;
    (void)reltime;
    /* Return ETIMEDOUT immediately to simulate timeout */
    return ETIMEDOUT;
}

/* Thread functions - stubs */
static inline pthread_t pthread_self(void) {
    return 1;  /* Always return same thread ID in UEFI */
}

static inline int pthread_equal(pthread_t t1, pthread_t t2) {
    return t1 == t2;
}

/* UEFI doesn't support thread creation */
#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1

static inline int pthread_create(pthread_t *thread, const void *attr,
                                  void *(*start_routine)(void *), void *arg) {
    (void)thread;
    (void)attr;
    (void)start_routine;
    (void)arg;
    return ENOSYS;  /* Not supported in UEFI */
}

static inline int pthread_join(pthread_t thread, void **retval) {
    (void)thread;
    (void)retval;
    return ENOSYS;  /* Not supported in UEFI */
}

static inline int pthread_detach(pthread_t thread) {
    (void)thread;
    return ENOSYS;  /* Not supported in UEFI */
}

#endif /* _UEFI_PTHREAD_H */
