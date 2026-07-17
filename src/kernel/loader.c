/*
 * src/kernel/loader.c
 *
 * Bare-metal kernel loader skeleton. This file provides commented
 * pseudo-implementations for the loader API in `loader.h`. The functions
 * below are intentionally non-complete and must be adapted to your kernel's
 * memory manager, process model, ELF parser, and scheduler.
 *
 * The goal is to show the steps the kernel must perform to safely start a
 * userspace program (like `ebts`) without relying on any host OS services.
 */

#include "loader.h"
#include <stddef.h>
#include <string.h>

/* Platform/kernel-specific headers you must implement/replace:
 * - paging and address-space management
 * - ELF parsing or binary format loader
 * - process table and scheduler interfaces
 * - device binding for console/terminals
 */

/* Placeholder types for illustration only. Replace in your kernel. */
typedef struct process_struct {
    process_id_t pid;
    const char *name;
    /* address space, thread/context info, IPC endpoints, resources */
    void *addr_space;
    void *entry_point;
} process_struct_t;

/* In-memory process table (skeleton) */
static process_struct_t *process_table = NULL; /* allocate/replace in kernel */

/* Internal helper: allocate a process struct. Kernel should provide safe allocator. */
static process_struct_t *alloc_process_struct(void) {
    /* TODO: replace with kernel allocator and process table management */
    return NULL;
}

/* Internal helper: parse and map binary into new address space. Return entry point. */
static void *map_binary_into_address_space(const void *binary, uint32_t size, void **out_addr_space) {
    /*
     * TODO:
     * 1) Validate binary format (ELF recommended) and parse program headers.
     * 2) Allocate a new page directory / address space for the process.
     * 3) For each loadable segment: allocate/mmap pages, copy data from binary,
     *    set proper permissions (r/w/x) in page tables.
     * 4) Return the process entry point (e.g., ELF e_entry) and the new
     *    address-space handle via out_addr_space.
     */
    (void)binary; (void)size; (void)out_addr_space;
    return NULL;
}

process_id_t loader_create_process(const char *name, const void *binary, uint32_t size) {
    if (!binary || size == 0) return LOADER_ERR_INVALID;

    /* 1) Allocate process structure */
    process_struct_t *proc = alloc_process_struct();
    if (!proc) return (process_id_t)LOADER_ERR_NOMEM;

    /* 2) Map binary into the process address space and get entry point */
    void *addr_space = NULL;
    void *entry = map_binary_into_address_space(binary, size, &addr_space);
    if (!entry) {
        /* cleanup proc */
        return (process_id_t)LOADER_ERR_FORMAT;
    }

    /* 3) Initialize process metadata (stack, registers, IPC endpoints, name) */
    proc->name = name ? strdup(name) : NULL; /* kernel must provide strdup or equivalent */
    proc->addr_space = addr_space;
    proc->entry_point = entry;

    /* 4) Assign PID and register process in process table */
    /* TODO: implement PID allocation and insertion into kernel process table */

    /* Return the new pid (placeholder negative on error) */
    return (process_id_t)LOADER_ERR_INTERNAL; /* replace with actual pid */
}

loader_result_t loader_start_process(process_id_t pid) {
    /*
     * Steps to start a process:
     * - Look up process_struct by pid
     * - Create initial thread context with registers:
     *     - Set instruction pointer to entry_point
     *     - Set stack pointer to allocated user stack top
     *     - Set CPU flags and segment selectors for user mode
     * - Register thread with scheduler and mark runnable
     */
    (void)pid;
    /* TODO: implement scheduler enqueue and context setup */
    return LOADER_ERR_INTERNAL;
}

loader_result_t loader_load_and_start_from_image(const char *name, const void *image, uint32_t size, process_id_t *out_pid) {
    process_id_t pid = loader_create_process(name, image, size);
    if (pid < 0) return (loader_result_t)pid;
    loader_result_t res = loader_start_process(pid);
    if (res != LOADER_OK) return res;
    if (out_pid) *out_pid = pid;
    return LOADER_OK;
}

/*
 * Notes on console/terminal binding (for `ebts`):
 * - On bare-metal microkernel, there is no POSIX PTY API. Instead, bind the
 *   userspace terminal process to a device driver or an IPC endpoint that
 *   implements a character device semantics.
 * - Typical approach:
 *   1) Kernel provides a console/display driver which exposes a device ID or
 *      message endpoint.
 *   2) When creating the userspace terminal, allocate or assign a device
 *      handle to the process (e.g., as a file descriptor-like integer or
 *      an IPC capability).
 *   3) The userspace terminal uses the provided IPC syscalls to send/receive
 *      characters to/from the display or input driver.
 *
 * This design avoids POSIX dependencies and works on bare-metal systems.
 */
