/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "platform_internal.h"

/**
 * Stub implementation of shell commands initialization
 * Full implementation requires ShellLib which may not be available
 */
EFI_STATUS WamrShellCommandsInit(void) {
    // Stub - shell commands not available without ShellLib
    return EFI_SUCCESS;
}

/**
 * Stub implementation of shell commands cleanup
 */
EFI_STATUS WamrShellCommandsCleanup(void) {
    // Stub - nothing to cleanup
    return EFI_SUCCESS;
}
