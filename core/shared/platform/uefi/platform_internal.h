/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _PLATFORM_INTERNAL_H
#define _PLATFORM_INTERNAL_H

/* Disable warnings for macro redefinitions - we intentionally override system headers */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmacro-redefined"
#pragma clang diagnostic ignored "-Wtypedef-redefinition"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcpp"
#endif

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
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef BH_PLATFORM_UEFI
#define BH_PLATFORM_UEFI
#endif

/* Pre-declare errno to avoid circular dependencies */
extern int errno;

/* Error number definitions for POSIX compatibility */
#define EPERM           1      /* Operation not permitted */
#define ENOENT          2      /* No such file or directory */
#define EINTR           4      /* Interrupted system call */
#define EIO             5      /* I/O error */
#define EBADF           9      /* Bad file number */
#define EAGAIN          11     /* Try again */
#define ENOMEM          12     /* Out of memory */
#define EACCES          13     /* Permission denied */
#define EFAULT          14     /* Bad address */
#define EBUSY           16     /* Device or resource busy */
#define EEXIST          17     /* File exists */
#define EINVAL          22     /* Invalid argument */
#define EMFILE          24     /* Too many open files */
#define ENOSPC          28     /* No space left on device */
#define ESPIPE          29     /* Illegal seek */
#define EDOM            33     /* Math argument out of domain */
#define ERANGE          34     /* Math result not representable */
#define ENOSYS          38     /* Function not implemented */
#define EWOULDBLOCK     EAGAIN /* Operation would block */
#define EILSEQ          84     /* Illegal byte sequence */
#define ETIMEDOUT       110    /* Connection timed out */

/* Prevent inclusion of system stdint.h, stdbool.h, stddef.h, stdarg.h */
#define _STDINT_H 1
#define _STDINT_H_ 1
#define __STDINT_H 1
#define _STDBOOL_H 1
#define _STDDEF_H 1
#define __STDDEF_H 1
#define _STDARG_H 1
#define __STDDEF_SIZE_T__
#define __need_size_t
#define __stdarg_va_arg_h
#define __stdarg_va_copy_h

/* Additional Clang header guards */
#define __CLANG_STDDEF_H
#define __CLANG_STDINT_H
#define _CLANG_STDINT_H
#define __STDDEF_H__
#define __STDINT_H__
#define ___STDDEF_H
#define ___STDINT_H

/* Prevent Clang's internal headers */
#define __stddef_size_t_h
#define __stddef_ptrdiff_t_h
#define __stddef_null_h
#define __stddef_nullptr_t_h
#define __stddef_offsetof_h
#define __stddef_wchar_t_h

/* Map UEFI types to standard C types for WAMR compatibility */
#ifndef uint8_t
typedef UINT8   uint8_t;
#endif
#ifndef int8_t
typedef INT8    int8_t;
#endif
#ifndef uint16_t
typedef UINT16  uint16_t;
#endif
#ifndef int16_t
typedef INT16   int16_t;
#endif
#ifndef uint32_t
typedef UINT32  uint32_t;
#endif
#ifndef int32_t
typedef INT32   int32_t;
#endif
#ifndef uint64_t
typedef UINT64  uint64_t;
#endif
#ifndef int64_t
typedef INT64   int64_t;
#endif
#ifndef uintptr_t
typedef UINTN   uintptr_t;
#endif
#ifndef intptr_t
typedef INTN    intptr_t;
#endif
#ifndef size_t
typedef UINTN   size_t;
#endif

/* Additional standard integer types for stdatomic.h compatibility */
typedef INT8    int_least8_t;
typedef UINT8   uint_least8_t;
typedef INT16   int_least16_t;
typedef UINT16  uint_least16_t;
typedef INT32   int_least32_t;
typedef UINT32  uint_least32_t;
typedef INT64   int_least64_t;
typedef UINT64  uint_least64_t;
typedef INT8    int_fast8_t;
typedef UINT8   uint_fast8_t;
typedef INT16   int_fast16_t;
typedef UINT16  uint_fast16_t;
typedef INT32   int_fast32_t;
typedef UINT32  uint_fast32_t;
typedef INT64   int_fast64_t;
typedef UINT64  uint_fast64_t;
typedef INT64   intmax_t;
typedef UINT64  uintmax_t;

/* Map BOOLEAN to bool for C compatibility */
#ifndef __cplusplus
#define bool _Bool
#define true 1
#define false 0
#else
typedef bool _Bool;
#endif

/* va_list for variadic functions */
typedef VA_LIST va_list;
#define va_start VA_START
#define va_end VA_END
#ifndef va_arg
#define va_arg VA_ARG
#endif
#ifndef va_copy
#define va_copy(dest, src) ((dest) = (src))
#endif

/* Integer limits */
#define UINT8_MAX    0xFF
#define UINT16_MAX   0xFFFF
#define UINT32_MAX   0xFFFFFFFFU
#define UINT64_MAX   0xFFFFFFFFFFFFFFFFULL
#define INT8_MIN     (-128)
#define INT8_MAX     127
#define INT16_MIN    (-32768)
#define INT16_MAX    32767
#define INT32_MIN    (-2147483647 - 1)
#define INT32_MAX    2147483647
#define INT64_MIN    (-9223372036854775807LL - 1)
#define INT64_MAX    9223372036854775807LL

/* Additional type limits for ARM64 */
#define INT_MIN      INT32_MIN
#define INT_MAX      INT32_MAX
#define UINT_MAX     UINT32_MAX
#define LONG_MIN     INT64_MIN
#define LONG_MAX     INT64_MAX
#define ULONG_MAX    UINT64_MAX
#define LLONG_MIN    INT64_MIN
#define LLONG_MAX    INT64_MAX
#define ULLONG_MAX   UINT64_MAX

/* Integer constant macros */
#define INT8_C(c)    c
#define INT16_C(c)   c
#define INT32_C(c)   c
#define INT64_C(c)   c##LL
#define UINT8_C(c)   c
#define UINT16_C(c)  c
#define UINT32_C(c)  c##U
#define UINT64_C(c)  c##ULL
#define INTMAX_C(c)  c##LL
#define UINTMAX_C(c) c##ULL

/* Pointer size limits - UEFI ARM64 uses 64-bit pointers */
#if defined(__aarch64__) || defined(__x86_64__) || defined(__riscv) && __riscv_xlen == 64
#define UINTPTR_MAX  UINT64_MAX
#define INTPTR_MAX   INT64_MAX
#define INTPTR_MIN   INT64_MIN
#define PTRDIFF_MAX  INT64_MAX
#define PTRDIFF_MIN  INT64_MIN
#define SIZE_MAX     UINT64_MAX
#else
#define UINTPTR_MAX  UINT32_MAX
#define INTPTR_MAX   INT32_MAX
#define INTPTR_MIN   INT32_MIN
#define PTRDIFF_MAX  INT32_MAX
#define PTRDIFF_MIN  INT32_MIN
#define SIZE_MAX     UINT32_MAX
#endif

/* Path limits */
#define PATH_MAX 4096

/* Standard C library functions using UEFI equivalents */
#define memcpy CopyMem
#define memset SetMem
#define memmove CopyMem
#define memcmp CompareMem

/* memchr implementation */
void *memchr(const void *s, int c, size_t n);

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

/* File handle abstraction for UEFI
 * Using INT32 for file handles (POSIX fd semantics)
 * Using void* for directory streams (pointer to internal structure)
 * -1 represents an invalid handle
 */
typedef INT32 os_file_handle;
typedef void* os_dir_stream;
typedef INT32 os_raw_file_handle;

static inline os_file_handle
os_get_invalid_handle(void)
{
    return (os_file_handle)-1;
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

/* Memory page size for UEFI */
static inline uint32_t
os_getpagesize(void)
{
    return 4096;  /* Standard page size for most architectures */
}

/* Time types and functions for POSIX compatibility */
typedef long time_t;
typedef int clockid_t;

struct timespec {
    time_t tv_sec;   /* seconds */
    long tv_nsec;    /* nanoseconds */
};

/* Clock IDs */
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
#define CLOCK_THREAD_CPUTIME_ID 3

/* Timer flags for clock_nanosleep and timer_settime */
#define TIMER_ABSTIME 1

/* clock_gettime implementation for UEFI */
static inline int clock_gettime(clockid_t clk_id, struct timespec *tp) {
    (void)clk_id;
    if (tp) {
        /* Return a simple time value based on UEFI timer */
        UINT64 time_us = uefi_get_time_us();
        tp->tv_sec = (time_t)(time_us / 1000000);
        tp->tv_nsec = (long)((time_us % 1000000) * 1000);
    }
    return 0;
}

/* pthread types - stubs for single-threaded UEFI */
typedef struct { int dummy; } pthread_mutex_t;
typedef struct { int dummy; } pthread_cond_t;
typedef struct { int dummy; } pthread_mutexattr_t;
typedef struct { int dummy; } pthread_condattr_t;
typedef UINT64 pthread_t;

/* Atomic operations provided by stdatomic.h */

/* Network byte order functions - stubs */
static inline uint16_t htons(uint16_t hostshort) {
    /* UEFI is typically little-endian, so swap bytes for network byte order */
    return (uint16_t)((hostshort >> 8) | (hostshort << 8));
}

static inline uint16_t ntohs(uint16_t netshort) {
    return htons(netshort);  /* Same operation */
}

uint32_t htonl(uint32_t hostlong);
uint32_t ntohl(uint32_t netlong);

/* POSIX types for file/socket operations */
typedef long ssize_t;
typedef long off_t;
typedef unsigned int mode_t;
typedef unsigned int socklen_t;

struct iovec {
    void *iov_base;
    size_t iov_len;
};

struct sockaddr {
    unsigned short sa_family;
    char sa_data[14];
};

struct dirent {
    long d_ino;
    off_t d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[256];
};

/* Directory entry types */
#define DT_UNKNOWN  0
#define DT_FIFO     1
#define DT_CHR      2
#define DT_DIR      4
#define DT_BLK      6
#define DT_REG      8
#define DT_LNK      10
#define DT_SOCK     12

struct stat {
    unsigned long st_dev;
    unsigned long st_ino;
    unsigned long st_nlink;
    unsigned int st_mode;
    unsigned int st_uid;
    unsigned int st_gid;
    unsigned long st_rdev;
    long st_size;
    long st_blksize;
    long st_blocks;
    struct timespec st_atim;
    struct timespec st_mtim;
    struct timespec st_ctim;
    /* Convenience aliases for timestamps */
    #define st_atime st_atim.tv_sec
    #define st_mtime st_mtim.tv_sec
    #define st_ctime st_ctim.tv_sec
};

/* File type bits in st_mode */
#define S_IFMT    0170000   /* File type mask */
#define S_IFREG   0100000   /* Regular file */
#define S_IFDIR   0040000   /* Directory */
#define S_IFCHR   0020000   /* Character device */
#define S_IFBLK   0060000   /* Block device */
#define S_IFIFO   0010000   /* FIFO */
#define S_IFLNK   0120000   /* Symbolic link */
#define S_IFSOCK  0140000   /* Socket */

/* lseek whence values */
#define SEEK_SET    0
#define SEEK_CUR    1
#define SEEK_END    2

/* nanosleep stub */
static inline int nanosleep(const struct timespec *req, struct timespec *rem) {
    (void)req;
    (void)rem;
    /* In UEFI, we can't really sleep - just return immediately */
    return 0;
}

/* sched_yield stub */
static inline int sched_yield(void) {
    /* No scheduler in UEFI - just return */
    return 0;
}

/* arc4random_buf stub */
static inline void arc4random_buf(void *buf, size_t nbytes) {
    /* UEFI doesn't have arc4random - fill with zeros for now */
    /* A real implementation would use UEFI's RNG protocol */
    memset(buf, 0, nbytes);
}

/* assert function - forward declaration (implementation in uefi_libc.c) */
void uefi_assert_fail(const char *expr, const char *file, int line);

/* assert macro */
#ifndef NDEBUG
#define assert(expr) ((void)((expr) ? 0 : (uefi_assert_fail(#expr, __FILE__, __LINE__), 0)))
#else
#define assert(expr) ((void)0)
#endif

/* static_assert stub for C11 compatibility */
#ifndef static_assert
#define static_assert(expr, msg) _Static_assert(expr, msg)
#endif

/* stdio stubs for UEFI */
typedef void FILE;
extern FILE *stderr;

static inline int fputs(const char *s, FILE *stream) {
    (void)s; (void)stream;
    return 0;
}

/* poll structure stub - UEFI doesn't have real poll support */
typedef unsigned long nfds_t;

struct pollfd {
    int fd;
    short events;
    short revents;
};

#define POLLIN    0x0001
#define POLLOUT   0x0004
#define POLLERR   0x0008
#define POLLHUP   0x0010
#define POLLNVAL  0x0020

static inline int poll(struct pollfd *fds, nfds_t nfds, int timeout) {
    (void)fds;
    (void)nfds;
    (void)timeout;
    /* UEFI doesn't support poll - return 0 (no events) */
    return 0;
}

/* ioctl stub - UEFI doesn't have ioctl */
#define FIONREAD  0x541B

static inline int ioctl(int fd, unsigned long request, ...) {
    (void)fd;
    (void)request;
    /* Return -1 to indicate not supported */
    errno = ENOSYS;
    return -1;
}

/* pthread mutex functions - stubs */
static inline int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr) {
    (void)mutex; (void)attr; return 0;
}
static inline int pthread_mutex_destroy(pthread_mutex_t *mutex) {
    (void)mutex; return 0;
}
static inline int pthread_mutex_lock(pthread_mutex_t *mutex) {
    (void)mutex; return 0;
}
static inline int pthread_mutex_unlock(pthread_mutex_t *mutex) {
    (void)mutex; return 0;
}

/* pthread condition variable functions - stubs */
static inline int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr) {
    (void)cond; (void)attr; return 0;
}
static inline int pthread_cond_destroy(pthread_cond_t *cond) {
    (void)cond; return 0;
}
static inline int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex) {
    (void)cond; (void)mutex; return ENOSYS;
}
static inline int pthread_cond_signal(pthread_cond_t *cond) {
    (void)cond; return 0;
}
static inline int pthread_cond_broadcast(pthread_cond_t *cond) {
    (void)cond; return 0;
}
static inline int pthread_cond_timedwait(pthread_cond_t *cond, pthread_mutex_t *mutex, const struct timespec *abstime) {
    (void)cond; (void)mutex; (void)abstime; return ETIMEDOUT;
}
static inline int pthread_cond_timedwait_relative_np(pthread_cond_t *cond, pthread_mutex_t *mutex, const struct timespec *reltime) {
    (void)cond; (void)mutex; (void)reltime; return ETIMEDOUT;
}

/* pthread condition variable attribute functions - stubs */
static inline int pthread_condattr_init(pthread_condattr_t *attr) {
    (void)attr; return 0;
}
static inline int pthread_condattr_destroy(pthread_condattr_t *attr) {
    (void)attr; return 0;
}
static inline int pthread_condattr_setclock(pthread_condattr_t *attr, clockid_t clock_id) {
    (void)attr; (void)clock_id; return 0;
}

/* Standard C library function declarations */
/* String functions - forward declarations (implementations in string.h) */
size_t strlen(const char *s);
size_t strnlen(const char *s, size_t maxlen);
char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, size_t n);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
int strcasecmp(const char *s1, const char *s2);
int strncasecmp(const char *s1, const char *s2, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strstr(const char *haystack, const char *needle);
char *strtok(char *str, const char *delim);
size_t strcspn(const char *s, const char *reject);
size_t strspn(const char *s, const char *accept);

/* Standard library functions */
int abs(int n);
long labs(long n);
long long llabs(long long n);
int atoi(const char *nptr);
long atol(const char *nptr);
long long atoll(const char *nptr);
long strtol(const char *nptr, char **endptr, int base);
unsigned long strtoul(const char *nptr, char **endptr, int base);
long long strtoll(const char *nptr, char **endptr, int base);
unsigned long long strtoull(const char *nptr, char **endptr, int base);
double strtod(const char *nptr, char **endptr);
void exit(int status);
void abort(void);
void bzero(void *s, size_t n);
void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *));
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *));

/* Printf-like functions - use UEFI equivalents */
int snprintf(char *str, size_t size, const char *format, ...);
int sprintf(char *str, const char *format, ...);
int vsnprintf(char *str, size_t size, const char *format, va_list ap);

/* String to float conversion */
float strtof(const char *nptr, char **endptr);

/* Character classification functions (ctype.h) - forward declarations */
int isalnum(int c);
int isalpha(int c);
int isdigit(int c);
int isxdigit(int c);
int islower(int c);
int isupper(int c);
int isspace(int c);
int isgraph(int c);
int isprint(int c);
int tolower(int c);
int toupper(int c);

/* Math functions - forward declarations */
/* Note: Math classification and basic functions are provided by math.c */
int isnan(double x);
int isinf(double x);
int signbit(double x);
double sqrt(double x);
double fabs(double x);
double floor(double x);
double ceil(double x);
double fmod(double x, double y);
double sin(double x);
double cos(double x);
double tan(double x);
double asin(double x);
double acos(double x);
double atan(double x);
double atan2(double y, double x);
double exp(double x);
double log(double x);
double log10(double x);
double pow(double x, double y);
double trunc(double x);
double rint(double x);

/* Float math functions - wrappers provided in uefi_libc.c */
float sqrtf(float x);
float fabsf(float x);
float floorf(float x);
float ceilf(float x);
float fmodf(float x, float y);
float truncf(float x);
float rintf(float x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float asinf(float x);
float acosf(float x);
float atanf(float x);
float atan2f(float y, float x);
float expf(float x);
float logf(float x);
float log10f(float x);
float powf(float x, float y);

/* Memory allocation macros for WAMR runtime */
#ifndef BH_MALLOC
#define BH_MALLOC wasm_runtime_malloc
#endif
#ifndef BH_FREE
#define BH_FREE wasm_runtime_free
#endif

#ifdef __cplusplus
}
#endif

/* Re-enable warnings */
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#endif /* end of _PLATFORM_INTERNAL_H */