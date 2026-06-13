/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_STDATOMIC_H
#define _UEFI_STDATOMIC_H

/* This is a minimal stdatomic.h implementation for UEFI platform */
#include "platform_internal.h"

/* UEFI doesn't have true threading, so atomic operations can be simple */
#define _Atomic(T) T

/* Memory order */
typedef enum {
    memory_order_relaxed,
    memory_order_consume,
    memory_order_acquire,
    memory_order_release,
    memory_order_acq_rel,
    memory_order_seq_cst
} memory_order;

/* Atomic types */
typedef _Atomic(_Bool) atomic_bool;
typedef _Atomic(int) atomic_int;
typedef _Atomic(unsigned int) atomic_uint;
typedef _Atomic(long) atomic_long;
typedef _Atomic(unsigned long) atomic_ulong;
typedef _Atomic(long long) atomic_llong;
typedef _Atomic(unsigned long long) atomic_ullong;
typedef _Atomic(uintptr_t) atomic_uintptr_t;

/* Atomic operations - simplified for single-threaded UEFI environment */
#define atomic_load(obj) (*(obj))
#define atomic_load_explicit(obj, order) (*(obj))
#define atomic_store(obj, val) ((void)(*(obj) = (val)))
#define atomic_store_explicit(obj, val, order) ((void)(*(obj) = (val)))
#define atomic_exchange(obj, val) __atomic_exchange_n(obj, val, __ATOMIC_SEQ_CST)
#define atomic_exchange_explicit(obj, val, order) __atomic_exchange_n(obj, val, order)
#define atomic_compare_exchange_weak(obj, expected, desired) \
    __atomic_compare_exchange_n(obj, expected, desired, 1, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define atomic_compare_exchange_strong(obj, expected, desired) \
    __atomic_compare_exchange_n(obj, expected, desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define atomic_fetch_add(obj, val) __atomic_fetch_add(obj, val, __ATOMIC_SEQ_CST)
#define atomic_fetch_add_explicit(obj, val, order) __atomic_fetch_add(obj, val, order)
#define atomic_fetch_sub(obj, val) __atomic_fetch_sub(obj, val, __ATOMIC_SEQ_CST)
#define atomic_fetch_sub_explicit(obj, val, order) __atomic_fetch_sub(obj, val, order)
#define atomic_fetch_or(obj, val) __atomic_fetch_or(obj, val, __ATOMIC_SEQ_CST)
#define atomic_fetch_or_explicit(obj, val, order) __atomic_fetch_or(obj, val, order)
#define atomic_fetch_and(obj, val) __atomic_fetch_and(obj, val, __ATOMIC_SEQ_CST)
#define atomic_fetch_and_explicit(obj, val, order) __atomic_fetch_and(obj, val, order)
#define atomic_fetch_xor(obj, val) __atomic_fetch_xor(obj, val, __ATOMIC_SEQ_CST)
#define atomic_fetch_xor_explicit(obj, val, order) __atomic_fetch_xor(obj, val, order)

/* Fences */
#define atomic_thread_fence(order) __atomic_thread_fence(order)
#define atomic_signal_fence(order) __atomic_signal_fence(order)

/* Initialization */
#define ATOMIC_VAR_INIT(value) (value)
#define atomic_init(obj, value) ((void)(*(obj) = (value)))

/* Lock-free property */
#define ATOMIC_BOOL_LOCK_FREE 2
#define ATOMIC_CHAR_LOCK_FREE 2
#define ATOMIC_SHORT_LOCK_FREE 2
#define ATOMIC_INT_LOCK_FREE 2
#define ATOMIC_LONG_LOCK_FREE 2
#define ATOMIC_LLONG_LOCK_FREE 2
#define ATOMIC_POINTER_LOCK_FREE 2

#endif /* _UEFI_STDATOMIC_H */
