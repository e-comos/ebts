/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 */
#include "heap.h"

#ifdef ECOMOS_BUILD
/* Heap: 0x501000 - 0x5F0000 (956 KB) */
#define HEAP_START ((char*)0x501000)
#define HEAP_END   ((char*)0x5F0000)

/*
 * Simple block header for a minimal free-list allocator.
 * Each allocation is preceded by a header storing its size and free flag.
 */
typedef struct block_header {
    size_t size;          /* payload size (not including header) */
    int    free;
    struct block_header* next;
} block_header_t;

#define HEADER_SIZE sizeof(block_header_t)

static block_header_t* heap_head = 0;

static void heap_init(void) {
    heap_head = (block_header_t*)HEAP_START;
    heap_head->size = (size_t)(HEAP_END - HEAP_START) - HEADER_SIZE;
    heap_head->free = 1;
    heap_head->next = 0;
}

void* ebts_malloc(size_t size) {
    if (size == 0) return 0;
    if (!heap_head) heap_init();

    /* Align to 4 bytes */
    size = (size + 3) & ~(size_t)3;

    block_header_t* cur = heap_head;
    while (cur) {
        if (cur->free && cur->size >= size) {
            /* Split block if remainder is large enough */
            if (cur->size >= size + HEADER_SIZE + 4) {
                block_header_t* next = (block_header_t*)((char*)cur + HEADER_SIZE + size);
                next->size = cur->size - size - HEADER_SIZE;
                next->free = 1;
                next->next = cur->next;
                cur->next  = next;
                cur->size  = size;
            }
            cur->free = 0;
            return (char*)cur + HEADER_SIZE;
        }
        cur = cur->next;
    }
    return 0; /* out of memory */
}

void ebts_free(void* ptr) {
    if (!ptr) return;
    block_header_t* hdr = (block_header_t*)((char*)ptr - HEADER_SIZE);
    hdr->free = 1;

    /* Coalesce with next free block */
    while (hdr->next && hdr->next->free) {
        hdr->size += HEADER_SIZE + hdr->next->size;
        hdr->next  = hdr->next->next;
    }
}

#else
/* Dev build: delegate to libc */
#include <stdlib.h>
void* ebts_malloc(size_t size) { return malloc(size); }
void  ebts_free(void* ptr)     { free(ptr); }
#endif /* ECOMOS_BUILD */
