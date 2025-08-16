/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _PLATFORM_INTERNAL_H
#define _PLATFORM_INTERNAL_H

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PrintLib.h>
#include <Library/TimerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Protocol/SimpleTextOut.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef BH_PLATFORM_UEFI
#define BH_PLATFORM_UEFI
#endif

/* Stack size of applet threads's native part.  */
#define BH_APPLET_PRESERVED_STACK_SIZE (32 * 1024)

/* Default thread priority */
#define BH_THREAD_DEFAULT_PRIORITY 0

/* UEFI doesn't have traditional threading support */
typedef UINT64 korp_tid;
typedef struct korp_mutex {
    BOOLEAN locked;
} korp_mutex;

typedef struct korp_cond {
    BOOLEAN signaled;
} korp_cond;

typedef struct korp_thread {
    korp_tid tid;
    void *stack;
    UINTN stack_size;
} korp_thread;

typedef struct korp_rwlock {
    korp_mutex mutex;
} korp_rwlock;

typedef struct korp_sem {
    UINTN count;
    UINTN max_count;
} korp_sem;

#define OS_THREAD_MUTEX_INITIALIZER { FALSE }

/* UEFI doesn't support thread-local storage traditionally */
#define os_thread_local_attribute

/* UEFI doesn't have socket support natively */
#define bh_socket_t INT32

/* File handle abstraction for UEFI */
typedef EFI_FILE_PROTOCOL* os_file_handle;
typedef EFI_FILE_PROTOCOL* os_dir_stream;
typedef EFI_FILE_PROTOCOL* os_raw_file_handle;

static inline os_file_handle
os_get_invalid_handle(void)
{
    return NULL;
}

/* Memory allocation tracking for UEFI */
typedef struct uefi_mem_block {
    void *ptr;
    UINTN size;
    struct uefi_mem_block *next;
} uefi_mem_block_t;

/* Global variables for UEFI platform */
extern EFI_SYSTEM_TABLE *gST;
extern EFI_BOOT_SERVICES *gBS;
extern EFI_RUNTIME_SERVICES *gRT;
extern uefi_mem_block_t *g_mem_blocks;

/* Platform specific functions */
EFI_STATUS
uefi_platform_init(EFI_SYSTEM_TABLE *SystemTable);

void
uefi_platform_destroy(void);

UINT64
uefi_get_time_us(void);

/* Thread management for UEFI (cooperative multitasking simulation) */
korp_tid
uefi_get_current_thread_id(void);

void
uefi_yield_execution(void);

#ifdef __cplusplus
}
#endif

#endif /* end of _PLATFORM_INTERNAL_H */