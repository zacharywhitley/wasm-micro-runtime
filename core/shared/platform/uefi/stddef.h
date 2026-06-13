/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _UEFI_STDDEF_H
#define _UEFI_STDDEF_H

/* This is a wrapper stddef.h for UEFI platform */
#include "platform_internal.h"

/* offsetof macro - only define if not already defined */
#ifndef offsetof
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif

/* NULL pointer */
#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *)0)
#endif
#endif

#endif /* _UEFI_STDDEF_H */
