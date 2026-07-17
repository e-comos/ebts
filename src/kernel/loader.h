/*
 * src/kernel/loader.h
 *
 * Bare-metal kernel loader skeleton API for loading userspace programs.
 *
 * This header declares a minimal, portable interface kernel implementers
 * can use as a starting point to add real process loading code. The
 * implementation in `loader.c` is intentionally a well-commented skeleton
 * with clear TODOs rather than a full implementation (address space
 * management, ELF parsing, and low-level paging are platform-specific).
 */

#ifndef KERNEL_LOADER_H
#define KERNEL_LOADER_H

#include <stdint.h>

/* Process identifier type (platform-specific). */
typedef int32_t process_id_t;

/* Loader result codes */
typedef enum loader_result {
    LOADER_OK = 0,
    LOADER_ERR_INVALID = -1,
    LOADER_ERR_NOMEM = -2,
    LOADER_ERR_FORMAT = -3,
    LOADER_ERR_INTERNAL = -4
} loader_result_t;

/*
 * Load a userspace binary into kernel-managed resources.
 *
 * Parameters:
 *  - `name`: human-readable name for the process/service (may be NULL)
 *  - `binary`: pointer to the binary blob (ELF, flat binary, or custom format)
 *  - `size`: size of the binary blob in bytes
 *
 * Returns:
 *  - a positive `process_id_t` on success (process created but not started),
 *  - negative loader_result_t on error.
 *
 * Notes for kernel implementers:
 *  - Parse the binary format (ELF recommended for real systems) and map
 *    program segments into the new process address space.
 *  - Allocate a user stack and set initial CPU context (registers, eip/rip).
 *  - Create IPC endpoints / service IDs and bind console/device handles
 *    if needed (for terminal devices, framebuffers, etc.).
 */
process_id_t loader_create_process(const char *name, const void *binary, uint32_t size);

/*
 * Start an already-created process. This should enqueue the process in the
 * scheduler and make it runnable. Returns LOADER_OK on success.
 */
loader_result_t loader_start_process(process_id_t pid);

/*
 * Example helper: load a binary from a filesystem or image and start it.
 * This convenience function may be implemented in terms of the two calls
 * above on systems that have a filesystem available to the kernel.
 */
loader_result_t loader_load_and_start_from_image(const char *name, const void *image, uint32_t size, process_id_t *out_pid);

#endif /* KERNEL_LOADER_H */
