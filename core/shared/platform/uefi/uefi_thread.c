/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "platform_internal.h"
#include "platform_api_vmcore.h"
#include "platform_api_extension.h"

/* Mutex operations */
int
os_mutex_init(korp_mutex *mutex)
{
    if (!mutex) {
        return BHT_ERROR;
    }
    
    mutex->locked = FALSE;
    return BHT_OK;
}

int
os_mutex_destroy(korp_mutex *mutex)
{
    if (!mutex) {
        return BHT_ERROR;
    }
    
    mutex->locked = FALSE;
    return BHT_OK;
}

int
os_mutex_lock(korp_mutex *mutex)
{
    if (!mutex) {
        return BHT_ERROR;
    }
    
    /* Simple spinlock implementation for UEFI */
    while (mutex->locked) {
        uefi_yield_execution();
    }
    
    mutex->locked = TRUE;
    return BHT_OK;
}

int
os_mutex_unlock(korp_mutex *mutex)
{
    if (!mutex) {
        return BHT_ERROR;
    }
    
    mutex->locked = FALSE;
    return BHT_OK;
}

/* Condition variable operations */
int
os_cond_init(korp_cond *cond)
{
    if (!cond) {
        return BHT_ERROR;
    }
    
    cond->signaled = FALSE;
    return BHT_OK;
}

int
os_cond_destroy(korp_cond *cond)
{
    if (!cond) {
        return BHT_ERROR;
    }
    
    cond->signaled = FALSE;
    return BHT_OK;
}

int
os_cond_wait(korp_cond *cond, korp_mutex *mutex)
{
    if (!cond || !mutex) {
        return BHT_ERROR;
    }
    
    /* Release the mutex while waiting */
    os_mutex_unlock(mutex);
    
    /* Wait for signal */
    while (!cond->signaled) {
        uefi_yield_execution();
    }
    
    /* Reacquire the mutex */
    os_mutex_lock(mutex);
    
    return BHT_OK;
}

int
os_cond_reltimedwait(korp_cond *cond, korp_mutex *mutex, uint64 useconds)
{
    uint64 start_time, current_time;
    
    if (!cond || !mutex) {
        return BHT_ERROR;
    }
    
    start_time = uefi_get_time_us();
    
    /* Release the mutex while waiting */
    os_mutex_unlock(mutex);
    
    /* Wait for signal or timeout */
    while (!cond->signaled) {
        current_time = uefi_get_time_us();
        if ((current_time - start_time) >= useconds) {
            /* Timeout occurred */
            os_mutex_lock(mutex);
            return BHT_ERROR;
        }
        uefi_yield_execution();
    }
    
    /* Reacquire the mutex */
    os_mutex_lock(mutex);
    
    return BHT_OK;
}

int
os_cond_signal(korp_cond *cond)
{
    if (!cond) {
        return BHT_ERROR;
    }
    
    cond->signaled = TRUE;
    return BHT_OK;
}

int
os_cond_broadcast(korp_cond *cond)
{
    /* Same as signal in our simple implementation */
    return os_cond_signal(cond);
}

/* Read-write lock operations */
int
os_rwlock_init(korp_rwlock *rwlock)
{
    if (!rwlock) {
        return BHT_ERROR;
    }
    
    return os_mutex_init(&rwlock->mutex);
}

int
os_rwlock_destroy(korp_rwlock *rwlock)
{
    if (!rwlock) {
        return BHT_ERROR;
    }
    
    return os_mutex_destroy(&rwlock->mutex);
}

int
os_rwlock_rdlock(korp_rwlock *rwlock)
{
    if (!rwlock) {
        return BHT_ERROR;
    }
    
    /* For simplicity, treat read lock same as write lock */
    return os_mutex_lock(&rwlock->mutex);
}

int
os_rwlock_wrlock(korp_rwlock *rwlock)
{
    if (!rwlock) {
        return BHT_ERROR;
    }
    
    return os_mutex_lock(&rwlock->mutex);
}

int
os_rwlock_unlock(korp_rwlock *rwlock)
{
    if (!rwlock) {
        return BHT_ERROR;
    }
    
    return os_mutex_unlock(&rwlock->mutex);
}

/* Semaphore operations */
int
os_sem_init(korp_sem *sem, unsigned int value)
{
    if (!sem) {
        return BHT_ERROR;
    }
    
    sem->count = value;
    sem->max_count = UINT32_MAX;
    return BHT_OK;
}

int
os_sem_destroy(korp_sem *sem)
{
    if (!sem) {
        return BHT_ERROR;
    }
    
    sem->count = 0;
    sem->max_count = 0;
    return BHT_OK;
}

int
os_sem_wait(korp_sem *sem)
{
    if (!sem) {
        return BHT_ERROR;
    }
    
    while (sem->count == 0) {
        uefi_yield_execution();
    }
    
    sem->count--;
    return BHT_OK;
}

int
os_sem_reltimedwait(korp_sem *sem, uint64 useconds)
{
    uint64 start_time, current_time;
    
    if (!sem) {
        return BHT_ERROR;
    }
    
    start_time = uefi_get_time_us();
    
    while (sem->count == 0) {
        current_time = uefi_get_time_us();
        if ((current_time - start_time) >= useconds) {
            return BHT_ERROR; /* Timeout */
        }
        uefi_yield_execution();
    }
    
    sem->count--;
    return BHT_OK;
}

int
os_sem_post(korp_sem *sem)
{
    if (!sem) {
        return BHT_ERROR;
    }
    
    if (sem->count < sem->max_count) {
        sem->count++;
    }
    
    return BHT_OK;
}

/* Thread operations - simplified for UEFI */
int
os_thread_create(korp_tid *tid, thread_start_routine_t start, void *arg,
                 unsigned int stack_size)
{
    /* UEFI doesn't support true threading, return error */
    (void)tid;
    (void)start;
    (void)arg;
    (void)stack_size;
    return BHT_ERROR;
}

int
os_thread_create_with_prio(korp_tid *tid, thread_start_routine_t start,
                          void *arg, unsigned int stack_size, int prio)
{
    /* UEFI doesn't support true threading, return error */
    (void)tid;
    (void)start;
    (void)arg;
    (void)stack_size;
    (void)prio;
    return BHT_ERROR;
}

int
os_thread_join(korp_tid thread, void **value_ptr)
{
    /* UEFI doesn't support threading, return error */
    (void)thread;
    (void)value_ptr;
    return BHT_ERROR;
}

int
os_thread_detach(korp_tid thread)
{
    /* UEFI doesn't support threading, return error */
    (void)thread;
    return BHT_ERROR;
}

void
os_thread_exit(void *retval)
{
    /* UEFI doesn't support threading, just return */
    (void)retval;
}

int
os_thread_cancel(korp_tid thread)
{
    /* UEFI doesn't support threading, return error */
    (void)thread;
    return BHT_ERROR;
}

int
os_thread_setcancelstate(int state, int *oldstate)
{
    /* UEFI doesn't support threading, return error */
    (void)state;
    (void)oldstate;
    return BHT_ERROR;
}

int
os_thread_setcanceltype(int type, int *oldtype)
{
    /* UEFI doesn't support threading, return error */
    (void)type;
    (void)oldtype;
    return BHT_ERROR;
}

void
os_thread_testcancel(void)
{
    /* UEFI doesn't support threading, do nothing */
}