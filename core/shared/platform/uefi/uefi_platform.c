/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "platform_internal.h"
#include "platform_api_vmcore.h"
#include "platform_api_extension.h"

/* Global UEFI system table pointers (provided by UEFI libraries) */
extern EFI_SYSTEM_TABLE *gST;
extern EFI_BOOT_SERVICES *gBS;
extern EFI_RUNTIME_SERVICES *gRT;

/* Memory tracking for cleanup */
uefi_mem_block_t *g_mem_blocks = NULL;
static BOOLEAN platform_initialized = FALSE;

EFI_STATUS
uefi_platform_init(EFI_SYSTEM_TABLE *SystemTable)
{
    if (platform_initialized) {
        return EFI_SUCCESS;
    }

    // gST, gBS, gRT are automatically initialized by UEFI library constructors
    // Just verify they're available
    if (!gST || !gBS || !gRT) {
        return EFI_NOT_READY;
    }

    g_mem_blocks = NULL;
    platform_initialized = TRUE;

    return EFI_SUCCESS;
}

void
uefi_platform_destroy(void)
{
    uefi_mem_block_t *block = g_mem_blocks;
    uefi_mem_block_t *next;
    
    /* Free all tracked memory blocks */
    while (block) {
        next = block->next;
        if (block->ptr) {
            gBS->FreePool(block->ptr);
        }
        gBS->FreePool(block);
        block = next;
    }
    
    g_mem_blocks = NULL;
    platform_initialized = FALSE;
}

int
bh_platform_init(void)
{
    if (!platform_initialized) {
        return -1;
    }
    return 0;
}

void
bh_platform_destroy(void)
{
    uefi_platform_destroy();
}

void *
os_malloc(unsigned size)
{
    EFI_STATUS Status;
    void *ptr = NULL;
    uefi_mem_block_t *block;
    
    if (!platform_initialized || size == 0) {
        return NULL;
    }
    
    Status = gBS->AllocatePool(EfiLoaderData, size, &ptr);
    if (EFI_ERROR(Status)) {
        return NULL;
    }
    
    /* Track the allocation */
    Status = gBS->AllocatePool(EfiLoaderData, sizeof(uefi_mem_block_t), (void**)&block);
    if (EFI_ERROR(Status)) {
        gBS->FreePool(ptr);
        return NULL;
    }
    
    block->ptr = ptr;
    block->size = size;
    block->next = g_mem_blocks;
    g_mem_blocks = block;
    
    return ptr;
}

void *
os_realloc(void *ptr, unsigned size)
{
    uefi_mem_block_t *block;
    void *new_ptr;
    UINTN old_size = 0;
    
    if (!platform_initialized) {
        return NULL;
    }
    
    if (ptr == NULL) {
        return os_malloc(size);
    }
    
    if (size == 0) {
        os_free(ptr);
        return NULL;
    }
    
    /* Find the old size */
    block = g_mem_blocks;
    while (block) {
        if (block->ptr == ptr) {
            old_size = block->size;
            break;
        }
        block = block->next;
    }
    
    new_ptr = os_malloc(size);
    if (new_ptr && old_size > 0) {
        gBS->CopyMem(new_ptr, ptr, old_size < size ? old_size : size);
    }
    
    if (ptr) {
        os_free(ptr);
    }
    
    return new_ptr;
}

void
os_free(void *ptr)
{
    uefi_mem_block_t *block, *prev = NULL;
    
    if (!platform_initialized || !ptr) {
        return;
    }
    
    /* Find and remove from tracking list */
    block = g_mem_blocks;
    while (block) {
        if (block->ptr == ptr) {
            if (prev) {
                prev->next = block->next;
            } else {
                g_mem_blocks = block->next;
            }
            
            gBS->FreePool(ptr);
            gBS->FreePool(block);
            return;
        }
        prev = block;
        block = block->next;
    }
    
    /* If not found in tracking, still try to free it */
    gBS->FreePool(ptr);
}

int
os_printf(const char *format, ...)
{
    VA_LIST Args;
    CHAR16 Buffer[1024];
    UINTN BufferSize = sizeof(Buffer);
    EFI_STATUS Status;
    
    if (!platform_initialized || !gST || !gST->ConOut) {
        return -1;
    }
    
    VA_START(Args, format);
    Status = UnicodeVSPrintAsciiFormat(Buffer, BufferSize, format, Args);
    VA_END(Args);
    
    if (EFI_ERROR(Status)) {
        return -1;
    }
    
    gST->ConOut->OutputString(gST->ConOut, Buffer);
    return 0;
}

int
os_vprintf(const char *format, va_list ap)
{
    CHAR16 Buffer[1024];
    UINTN BufferSize = sizeof(Buffer);
    EFI_STATUS Status;
    
    if (!platform_initialized || !gST || !gST->ConOut) {
        return -1;
    }
    
    Status = UnicodeVSPrintAsciiFormat(Buffer, BufferSize, format, ap);
    if (EFI_ERROR(Status)) {
        return -1;
    }
    
    gST->ConOut->OutputString(gST->ConOut, Buffer);
    return 0;
}

UINT64
uefi_get_time_us(void)
{
    UINT64 Frequency;
    UINT64 Counter;
    
    if (!platform_initialized) {
        return 0;
    }
    
    /* Use performance counter if available */
    Frequency = GetPerformanceCounterProperties(NULL, NULL);
    if (Frequency == 0) {
        return 0;
    }
    
    Counter = GetPerformanceCounter();
    return (Counter * 1000000) / Frequency;
}

uint64
os_time_get_boot_us(void)
{
    return uefi_get_time_us();
}

uint64
os_time_thread_cputime_us(void)
{
    return uefi_get_time_us();
}

korp_tid
uefi_get_current_thread_id(void)
{
    /* UEFI runs in single thread context, return a constant */
    return 1;
}

korp_tid
os_self_thread(void)
{
    return uefi_get_current_thread_id();
}

uint8 *
os_thread_get_stack_boundary(void)
{
    /* UEFI stack boundary detection is complex, return NULL for safety */
    return NULL;
}

void
os_thread_jit_write_protect_np(bool enabled)
{
    /* UEFI doesn't have memory protection APIs like this */
    (void)enabled;
}

void
uefi_yield_execution(void)
{
    /* In UEFI, we can't really yield, but we can process events */
    if (platform_initialized && gBS) {
        UINTN EventIndex;
        gBS->WaitForEvent(0, NULL, &EventIndex);
    }
}