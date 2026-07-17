/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 *
 * compat.h - maps standard C names to ECLib/ebts equivalents for ECOMOS_BUILD.
 * Auto-included via -include src/compat.h in ECOMOS_BUILD CFLAGS.
 */
#ifndef EBTS_COMPAT_H
#define EBTS_COMPAT_H

#ifdef ECOMOS_BUILD

#include <eclib/utils.h>
#include "utils/heap.h"

/* string.h equivalents → ECLib implementations */
#define strlen   eclib_strlen
#define strncpy  eclib_strncpy
#define strcmp   eclib_strcmp
#define strncmp  eclib_strncmp
#define strstr   eclib_strstr
#define strchr   eclib_strchr
#define strrchr  eclib_strrchr
#define strtok   eclib_strtok
#define memcpy   eclib_memcpy
#define memmove  eclib_memmove
#define memset   eclib_memset
#define snprintf eclib_snprintf

/* strcpy: not in eclib_utils, provide inline */
static inline char* strcpy(char* d, const char* s) {
    char* r = d;
    while ((*d++ = *s++));
    return r;
}

/* stdlib.h equivalents → ebts static heap */
#define malloc  ebts_malloc
#define free    ebts_free

#endif /* ECOMOS_BUILD */
#endif /* EBTS_COMPAT_H */
