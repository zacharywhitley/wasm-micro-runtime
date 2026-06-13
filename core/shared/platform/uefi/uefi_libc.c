/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "platform_internal.h"

/* Enable SSE for floating-point functions in this file (required for UEFI) */
#if defined(__GNUC__) && defined(BH_PLATFORM_UEFI) && defined(__x86_64__)
#pragma GCC target("sse")
#endif

/* Global errno variable */
int errno = 0;

/* Global stderr stub */
FILE *stderr = (FILE *)0;

/* Assert failure implementation */
void uefi_assert_fail(const char *expr, const char *file, int line) {
    (void)expr;
    (void)file;
    (void)line;
    /* In UEFI, we can't easily print - just hang */
    while (1) { /* Halt */ }
}

/* Memory functions */
void *memchr(const void *s, int c, size_t n) {
    const unsigned char *p = (const unsigned char *)s;
    while (n--) {
        if (*p == (unsigned char)c)
            return (void *)p;
        p++;
    }
    return NULL;
}

/* Character classification functions */
int isalnum(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

int isalpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int isdigit(int c) {
    return (c >= '0' && c <= '9');
}

int isxdigit(int c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int islower(int c) {
    return (c >= 'a' && c <= 'z');
}

int isupper(int c) {
    return (c >= 'A' && c <= 'Z');
}

int isspace(int c) {
    return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v');
}

int isgraph(int c) {
    return (c > 32 && c < 127);
}

int isprint(int c) {
    return (c >= 32 && c < 127);
}

int tolower(int c) {
    if (c >= 'A' && c <= 'Z')
        return c + ('a' - 'A');
    return c;
}

int toupper(int c) {
    if (c >= 'a' && c <= 'z')
        return c - ('a' - 'A');
    return c;
}

/* String functions */
size_t strlen(const char *s) {
    size_t len = 0;
    while (*s++) len++;
    return len;
}

size_t strnlen(const char *s, size_t maxlen) {
    size_t len = 0;
    while (len < maxlen && *s++) len++;
    return len;
}

char *strcpy(char *dest, const char *src) {
    char *d = dest;
    while ((*d++ = *src++));
    return dest;
}

char *strncpy(char *dest, const char *src, size_t n) {
    char *d = dest;
    while (n && (*d++ = *src++)) n--;
    while (n--) *d++ = '\0';
    return dest;
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) { s1++; s2++; }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && (*s1 == *s2)) { s1++; s2++; n--; }
    return n ? *(unsigned char *)s1 - *(unsigned char *)s2 : 0;
}

char *strchr(const char *s, int c) {
    while (*s && *s != (char)c) s++;
    return *s == (char)c ? (char *)s : NULL;
}

char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s) {
        if (*s == (char)c) last = s;
        s++;
    }
    return (char *)last;
}

char *strstr(const char *haystack, const char *needle) {
    if (!*needle) return (char *)haystack;
    for (; *haystack; haystack++) {
        const char *h = haystack;
        const char *n = needle;
        while (*h && *n && *h == *n) { h++; n++; }
        if (!*n) return (char *)haystack;
    }
    return NULL;
}

/* Helper for case-insensitive comparison */
static inline char tolower_char(char c) {
    if (c >= 'A' && c <= 'Z')
        return c + ('a' - 'A');
    return c;
}

int strcasecmp(const char *s1, const char *s2) {
    while (*s1 && (tolower_char(*s1) == tolower_char(*s2))) {
        s1++;
        s2++;
    }
    return tolower_char(*(unsigned char *)s1) - tolower_char(*(unsigned char *)s2);
}

int strncasecmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && (tolower_char(*s1) == tolower_char(*s2))) {
        s1++;
        s2++;
        n--;
    }
    return n ? (tolower_char(*(unsigned char *)s1) - tolower_char(*(unsigned char *)s2)) : 0;
}

/* strtok implementation */
char *strtok(char *str, const char *delim) {
    static char *last;
    char *token;

    if (str == NULL)
        str = last;

    if (str == NULL)
        return NULL;

    /* Skip leading delimiters */
    while (*str && strchr(delim, *str))
        str++;

    if (*str == '\0') {
        last = NULL;
        return NULL;
    }

    token = str;

    /* Find end of token */
    while (*str && !strchr(delim, *str))
        str++;

    if (*str) {
        *str = '\0';
        last = str + 1;
    } else {
        last = NULL;
    }

    return token;
}

/* strcspn - return length of prefix not containing chars from reject */
size_t strcspn(const char *s, const char *reject) {
    size_t count = 0;
    while (*s) {
        if (strchr(reject, *s))
            break;
        s++;
        count++;
    }
    return count;
}

/* strspn - return length of prefix containing only chars from accept */
size_t strspn(const char *s, const char *accept) {
    size_t count = 0;
    while (*s && strchr(accept, *s)) {
        s++;
        count++;
    }
    return count;
}

/* Simple snprintf implementation for UEFI */
int snprintf(char *str, size_t size, const char *format, ...) {
    /* For now, return 0 - full implementation would require vararg processing */
    /* WAMR's libc-builtin will provide more complete implementations */
    (void)str;
    (void)size;
    (void)format;
    return 0;
}

int sprintf(char *str, const char *format, ...) {
    /* For now, return 0 - full implementation would require vararg processing */
    (void)str;
    (void)format;
    return 0;
}

int vsnprintf(char *str, size_t size, const char *format, va_list ap) {
    /* For now, return 0 - full implementation would require vararg processing */
    (void)str;
    (void)size;
    (void)format;
    (void)ap;
    return 0;
}

/* bsearch implementation */
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *)) {
    const char *base_ptr = (const char *)base;

    while (nmemb > 0) {
        size_t mid = nmemb / 2;
        const void *mid_ptr = base_ptr + mid * size;
        int cmp = compar(key, mid_ptr);

        if (cmp == 0)
            return (void *)mid_ptr;
        else if (cmp < 0)
            nmemb = mid;
        else {
            base_ptr = (const char *)mid_ptr + size;
            nmemb = nmemb - mid - 1;
        }
    }

    return NULL;
}

double strtod(const char *nptr, char **endptr) {
    /* Basic implementation - just handle simple cases */
    double result = 0.0;
    double sign = 1.0;

    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1.0; nptr++; }
    else if (*nptr == '+') nptr++;

    while (*nptr >= '0' && *nptr <= '9') {
        result = result * 10.0 + (*nptr - '0');
        nptr++;
    }

    if (*nptr == '.') {
        double frac = 0.1;
        nptr++;
        while (*nptr >= '0' && *nptr <= '9') {
            result += (*nptr - '0') * frac;
            frac *= 0.1;
            nptr++;
        }
    }

    if (endptr) *endptr = (char *)nptr;
    return sign * result;
}

float strtof(const char *nptr, char **endptr) {
    /* Float version of strtod */
    return (float)strtod(nptr, endptr);
}

/* Float math functions - simple wrappers around double versions
 * Note: fabsf, floorf, ceilf, sqrtf, truncf, rintf are provided by math.c
 * Only include functions NOT in math.c
 */
float fmodf(float x, float y) { return (float)fmod((double)x, (double)y); }
float sinf(float x) { return (float)sin((double)x); }
float cosf(float x) { return (float)cos((double)x); }
float tanf(float x) { return (float)tan((double)x); }
float asinf(float x) { return (float)asin((double)x); }
float acosf(float x) { return (float)acos((double)x); }
float atanf(float x) { return (float)atan((double)x); }
float atan2f(float y, float x) { return (float)atan2((double)y, (double)x); }
float expf(float x) { return (float)exp((double)x); }
float logf(float x) { return (float)log((double)x); }
float log10f(float x) { return (float)log10((double)x); }
float powf(float x, float y) { return (float)pow((double)x, (double)y); }

/* stdlib functions */
int atoi(const char *nptr) {
    return (int)strtol(nptr, NULL, 10);
}

long atol(const char *nptr) {
    return strtol(nptr, NULL, 10);
}

long long atoll(const char *nptr) {
    return strtoll(nptr, NULL, 10);
}

long strtol(const char *nptr, char **endptr, int base) {
    long result = 0;
    int sign = 1;

    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') nptr++;

    if (base == 0) {
        if (*nptr == '0') {
            nptr++;
            if (*nptr == 'x' || *nptr == 'X') {
                base = 16;
                nptr++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }

    while (*nptr) {
        int digit;
        if (*nptr >= '0' && *nptr <= '9')
            digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z')
            digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z')
            digit = *nptr - 'A' + 10;
        else
            break;

        if (digit >= base)
            break;

        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char *)nptr;
    return sign * result;
}

unsigned long strtoul(const char *nptr, char **endptr, int base) {
    unsigned long result = 0;

    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '+') nptr++;

    if (base == 0) {
        if (*nptr == '0') {
            nptr++;
            if (*nptr == 'x' || *nptr == 'X') {
                base = 16;
                nptr++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }

    while (*nptr) {
        int digit;
        if (*nptr >= '0' && *nptr <= '9')
            digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z')
            digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z')
            digit = *nptr - 'A' + 10;
        else
            break;

        if (digit >= base)
            break;

        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char *)nptr;
    return result;
}

long long strtoll(const char *nptr, char **endptr, int base) {
    long long result = 0;
    int sign = 1;

    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') nptr++;

    if (base == 0) {
        if (*nptr == '0') {
            nptr++;
            if (*nptr == 'x' || *nptr == 'X') {
                base = 16;
                nptr++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }

    while (*nptr) {
        int digit;
        if (*nptr >= '0' && *nptr <= '9')
            digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z')
            digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z')
            digit = *nptr - 'A' + 10;
        else
            break;

        if (digit >= base)
            break;

        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char *)nptr;
    return sign * result;
}

unsigned long long strtoull(const char *nptr, char **endptr, int base) {
    unsigned long long result = 0;

    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '+') nptr++;

    if (base == 0) {
        if (*nptr == '0') {
            nptr++;
            if (*nptr == 'x' || *nptr == 'X') {
                base = 16;
                nptr++;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    }

    while (*nptr) {
        int digit;
        if (*nptr >= '0' && *nptr <= '9')
            digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z')
            digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z')
            digit = *nptr - 'A' + 10;
        else
            break;

        if (digit >= base)
            break;

        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char *)nptr;
    return result;
}

long labs(long n) {
    return n < 0 ? -n : n;
}

int abs(int n) {
    return n < 0 ? -n : n;
}

long long llabs(long long n) {
    return n < 0 ? -n : n;
}

void abort(void) {
    /* In UEFI, just halt */
    while (1) { /* Halt */ }
}

void exit(int status) {
    (void)status;
    /* In UEFI, we can't really exit - just return */
}

void bzero(void *s, size_t n) {
    memset(s, 0, n);
}

/* qsort implementation */
static void swap_bytes(char *a, char *b, size_t size) {
    while (size--) {
        char tmp = *a;
        *a++ = *b;
        *b++ = tmp;
    }
}

void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *)) {
    if (nmemb < 2) return;

    char *base_ptr = (char *)base;
    char *pivot = base_ptr;
    char *i = base_ptr + size;
    char *j = base_ptr + (nmemb - 1) * size;

    while (i <= j) {
        while (i <= j && compar(i, pivot) <= 0) i += size;
        while (i <= j && compar(j, pivot) > 0) j -= size;
        if (i < j) {
            swap_bytes(i, j, size);
        }
    }

    if (j != pivot) {
        swap_bytes(pivot, j, size);
    }

    size_t left = (j - base_ptr) / size;
    size_t right = nmemb - left - 1;

    if (left > 0)
        qsort(base_ptr, left, size, compar);
    if (right > 0)
        qsort(j + size, right, size, compar);
}

/* Math functions - basic implementations for UEFI
 * These are simplified implementations. For production use,
 * consider linking a proper math library like fdlibm
 */

/* Helper: absolute value for double */
static inline double _fabs(double x) {
    return x < 0.0 ? -x : x;
}

double sin(double x) {
    /* Taylor series approximation for sin(x)
     * sin(x) ≈ x - x³/3! + x⁵/5! - x⁷/7! + ...
     * This is a simple approximation, good for small angles
     */
    double term = x;
    double sum = x;
    int i;

    /* Normalize to [-π, π] range (simplified) */
    while (x > 3.14159265358979323846) x -= 2.0 * 3.14159265358979323846;
    while (x < -3.14159265358979323846) x += 2.0 * 3.14159265358979323846;

    term = x;
    sum = x;
    for (i = 1; i < 10; i++) {
        term *= -x * x / ((2 * i) * (2 * i + 1));
        sum += term;
    }
    return sum;
}

double cos(double x) {
    /* cos(x) = sin(x + π/2) */
    return sin(x + 3.14159265358979323846 / 2.0);
}

double tan(double x) {
    double c = cos(x);
    if (_fabs(c) < 1e-10) {
        errno = ERANGE;
        return 0.0;  /* Undefined */
    }
    return sin(x) / c;
}

double asin(double x) {
    /* Simple approximation using Taylor series
     * asin(x) ≈ x + x³/6 + 3x⁵/40 + ...
     */
    if (_fabs(x) > 1.0) {
        errno = EDOM;
        return 0.0;
    }

    double x2 = x * x;
    double x3 = x * x2;
    double x5 = x3 * x2;

    return x + x3 / 6.0 + 3.0 * x5 / 40.0;
}

double acos(double x) {
    /* acos(x) = π/2 - asin(x) */
    return 3.14159265358979323846 / 2.0 - asin(x);
}

double exp(double x) {
    /* Taylor series for e^x
     * e^x = 1 + x + x²/2! + x³/3! + ...
     */
    double sum = 1.0;
    double term = 1.0;
    int i;

    for (i = 1; i < 20; i++) {
        term *= x / i;
        sum += term;
        if (_fabs(term) < 1e-10) break;
    }
    return sum;
}

double log(double x) {
    /* Natural logarithm using series expansion
     * For x near 1: ln(x) = (x-1) - (x-1)²/2 + (x-1)³/3 - ...
     */
    if (x <= 0.0) {
        errno = EDOM;
        return 0.0;
    }

    if (x == 1.0) return 0.0;

    /* For values far from 1, use ln(x) = ln(x/e^k) + k
     * This is a simplified implementation
     */
    double result = 0.0;

    /* Normalize to range [0.5, 2.0] */
    while (x > 2.0) {
        x /= 2.718281828459045;
        result += 1.0;
    }
    while (x < 0.5) {
        x *= 2.718281828459045;
        result -= 1.0;
    }

    /* Use series expansion around 1 */
    double y = x - 1.0;
    double term = y;
    double sum = y;
    int i;

    for (i = 2; i < 20; i++) {
        term *= -y;
        sum += term / i;
        if (_fabs(term / i) < 1e-10) break;
    }

    return result + sum;
}

double log10(double x) {
    /* log10(x) = ln(x) / ln(10) */
    if (x <= 0.0) {
        errno = EDOM;
        return 0.0;
    }
    return log(x) / 2.302585092994046;  /* ln(10) */
}

double fmod(double x, double y) {
    /* Floating point modulo */
    if (y == 0.0) {
        errno = EDOM;
        return 0.0;
    }

    double quot = x / y;
    long long iquot = (long long)quot;
    return x - (iquot * y);
}
