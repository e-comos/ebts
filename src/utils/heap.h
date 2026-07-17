/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 *
 * heap.h - bare-metal static heap for ECOMOS_BUILD
 */
#ifndef EBTS_HEAP_H
#define EBTS_HEAP_H

#include <stddef.h>

void* ebts_malloc(size_t size);
void  ebts_free(void* ptr);

#endif /* EBTS_HEAP_H */
