/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_ASSERT_H
#define _UEFI_ASSERT_H

/* This is a wrapper assert.h for UEFI platform */
#include "platform_internal.h"

/* Simple assert implementation for UEFI */
#ifdef NDEBUG
#define assert(expr) ((void)0)
#else
#define assert(expr) \
    ((void)((expr) ? 0 : \
        (uefi_assert_fail(#expr, __FILE__, __LINE__), 0)))
#endif

/* Assert failure function - forward declaration */
void uefi_assert_fail(const char *expr, const char *file, int line);

#endif /* _UEFI_ASSERT_H */
