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

#include <string.h>
#include <stddef.h>
#include "utils/heap.h"

/* string.h equivalents → ECLib implementations available in the installed library */
/* Keep the standard C names intact; the bare-metal ECLib archive exports them directly. */

/* stdlib.h equivalents → ebts static heap */
#define malloc  ebts_malloc
#define free    ebts_free

#endif /* ECOMOS_BUILD */
#endif /* EBTS_COMPAT_H */
