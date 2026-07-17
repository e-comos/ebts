# E-comOS Userspace Integration Guide

## Overview

E-comOS follows a pure microkernel architecture where **each component is a separate repository**. The kernel provides minimal privileged operations while all services run in userspace.

## Architecture

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   EBTS Terminal │    │  Display Service│    │  File Service   │
│  (separate repo)│    │  (separate repo)│    │  (separate repo)│
└─────────┬───────┘    └─────────┬───────┘    └─────────┬───────┘
          │                      │                      │
          └──────────────────────┼──────────────────────┘
                                 │ IPC System Calls
                    ┌────────────┴────────────┐
                    │   E-comOS Microkernel   │
                    │    (this repository)    │
                    └─────────────────────────┘
```

## System Calls Interface

The kernel provides 5 minimal system calls:

```c
#define SYS_IPC_SEND        1  // Cross-address-space message passing
#define SYS_IPC_RECEIVE     2  // Receive message (blocking)
#define SYS_THREAD_YIELD    3  // Yield CPU to scheduler
#define SYS_ADDRESS_MAP     4  // Map physical page (privileged)
#define SYS_IRQ_WAIT        5  // Wait for hardware interrupt
```

## Creating Userspace Programs

### 1. Repository Structure
Create separate repositories for each service:
```
ebts-terminal/          # Terminal service
├── src/
│   ├── main.c
│   └── syscall.h
├── Makefile
└── README.md

display-service/        # VGA/Graphics service
├── src/
├── Makefile
└── README.md
```

### 2. System Call Wrapper
Include this in your userspace programs:

```c
// syscall.h
#include <stdint.h>

static inline long syscall(uint32_t num, uint32_t arg1, uint32_t arg2, uint32_t arg3) {
    long ret;
    asm volatile("int $0x80" 
                : "=a"(ret) 
                : "a"(num), "b"(arg1), "c"(arg2), "d"(arg3)
                : "memory");
    return ret;
}
```

### 3. Program Entry Point
```c
// main.c
#include "syscall.h"

void _start(void) {
    // Your program logic here
    
    // Communicate with other services via IPC
    syscall(SYS_IPC_SEND, target_service, message_ptr, 0);
    
    // Yield to scheduler when idle
    syscall(SYS_THREAD_YIELD, 0, 0, 0);
}
```

### 4. Build Configuration
```makefile
# Makefile
CC = gcc
CFLAGS = -m32 -ffreestanding -nostdlib -fno-builtin
LDFLAGS = -m elf_i386 -T user.ld

program.bin: main.o
	$(LD) $(LDFLAGS) -o $@ $^

main.o: main.c
	$(CC) $(CFLAGS) -c $< -o $@
```

## Kernel Integration

### 1. Program Loader Interface
The kernel provides a program loader interface:

```c
// In kernel
#include <kernel/loader.h>

// Load external program
process_id_t load_user_program(const char* name, void* data, uint32_t size);

// Example: Start EBTS terminal
int start_ebts(void) {
    // Load EBTS binary from external source
    process_id_t pid = process_create(PROCESS_TYPE_USER, ebts_entry_point);
    return (pid > 0) ? 0 : -1;
}
```

### 2. Kernel Modifications
To integrate your userspace program:

1. **Add loader function** in `src/kernel/loader.c`
2. **Call from kernel main** in `src/kernel/main.c`
3. **Build kernel** with `make kernel`

Example integration:
```c
// In kernel_main()
vga_print("Starting user services...\n");

if (start_ebts() == 0) {
    vga_print("EBTS Terminal: RUNNING\n");
}

if (start_display_service() == 0) {
    vga_print("Display Service: RUNNING\n");
}
```

## IPC Communication

Services communicate via IPC messages:

```c
struct ipc_message {
    uint32_t type;
    uint32_t size;
    void* data;
};

// Send message to display service
struct ipc_message msg = {
    .type = MSG_DISPLAY_TEXT,
    .size = strlen(text),
    .data = text
};
syscall(SYS_IPC_SEND, display_service_id, &msg, 0);
```

## Example: EBTS Terminal Integration

### 1. EBTS Repository Structure
```
ebts-terminal/
├── src/
│   ├── ebts.c          # Main terminal logic
│   ├── syscall.h       # System call interface
│   └── commands.c      # Command handlers
├── Makefile
└── README.md
```

### 2. Kernel Integration
```c
// In kernel loader.c
int start_ebts(void) {
    vga_print("Loading EBTS from external repository...\n");
    
    // In real system: load from filesystem/network
    process_id_t ebts_pid = process_create(PROCESS_TYPE_USER, ebts_entry);
    
    if (ebts_pid > 0) {
        vga_print("EBTS started as process ID: ");
        // Print process ID
        return 0;
    }
    return -1;
}
```

### 3. Build Process
```bash
# Build kernel
cd ecomos-kernel/
make kernel

# Build EBTS (separate repo)
cd ../ebts-terminal/
make

# Link together (deployment script)
./scripts/create-system-image.sh
```

## Best Practices

1. **Separation of Concerns**: Each service in its own repository
2. **Minimal Kernel**: Only privileged operations in kernel
3. **IPC Communication**: Services talk via message passing
4. **Process Isolation**: Each service runs in separate address space
5. **Service Discovery**: Use well-known service IDs for core services

## Repository Examples

- **Kernel**: `ecomos-kernel` (this repo)
- **Terminal**: `ebts-terminal`
- **Display**: `ecomos-display-service`
- **Filesystem**: `ecomos-fs-service`
- **Network**: `ecomos-net-service`

## Getting Started

1. Clone kernel repository
2. Create your userspace service repository
3. Implement system call interface
4. Add loader function to kernel
5. Build and test integration

For questions, see the microkernel philosophy documentation in `docs/microkernel-principles.md`.

### Development helper: kernel loader stub

This repository includes a development helper `examples/kernel_loader_stub.c` that demonstrates how a kernel-like loader can:

- allocate a PTY for the userspace process,
- fork and set up the child's controlling TTY,
- exec the userspace binary (e.g. `./ebts`).

Use this example to prototype integration and to validate userspace behavior before implementing a true kernel `process_create` that sets up address spaces and CPU context. The example lives at `examples/kernel_loader_stub.c` and can be built with:

```bash
cd examples
make
./kernel_loader_stub ./ebts
```

Adapt the logic when porting to kernel code: replace fork/exec with binary loading into a new process address space, map pages, set registers, and enqueue the process for scheduling.

## Bare-metal kernel loader skeleton

This repository includes a kernel-side loader skeleton at `src/kernel/loader.h` and
`src/kernel/loader.c`. These are not full implementations but provide a clear
checklist and API for integrating userspace programs (like `ebts`) on bare-metal
microkernel systems.

Key points the loader skeleton demonstrates and that your kernel must handle:

- Binary parsing and mapping (ELF or chosen format): map program segments
    into the new process address space and set memory permissions.
- Stack allocation and initial CPU context: set user-mode registers,
    instruction pointer (entry point), and stack pointer.
- Process table and PID allocation: register the process with the kernel
    and create scheduler-ready thread contexts.
- Console/device binding: assign a device handle or IPC capability so the
    terminal process can send/receive characters without POSIX PTYs.

Use `loader.c` as a template: replace placeholder helpers with your kernel's
memory manager, ELF parser, scheduler, and IPC device model. The file contains
comments and TODOs describing where platform-specific code belongs.

## No POSIX on target — use IPC-based console

Important: the E-comOS target is **not** POSIX-compliant. Do not rely on
`fork`, `exec`, `posix_openpt`, PTYs, or standard libc file descriptors on
target hardware. Instead, the kernel exposes IPC endpoints / capabilities for
drivers and services. The terminal must use the kernel IPC syscalls to talk
to a display/input service.

Suggested minimal console IPC protocol
-------------------------------------
- Kernel / Display Service exports a well-known service id (`DISPLAY_SERVICE_ID`).
- Messages are fixed-format or tagged; example message types:

```c
#define MSG_CONSOLE_WRITE 1 // payload: bytes to display
#define MSG_CONSOLE_READ  2 // payload: none; display service replies with data
#define MSG_CONSOLE_POLL  3 // ask whether input is available
```

Kernel-side pseudo-code (display service):

```c
void display_service_loop(void) {
        struct ipc_message msg;
        while (1) {
                syscall(SYS_IPC_RECEIVE, &msg, 0, 0);
                switch (msg.type) {
                case MSG_CONSOLE_WRITE:
                        // render msg.data (size msg.size) to framebuffer/console
                        break;
                case MSG_CONSOLE_READ:
                        // if input available, reply to sender with MSG_CONSOLE_WRITE containing input bytes
                        break;
                }
        }
}
```

Userspace terminal (ebts) example using syscall wrapper:

```c
// send text to display
struct ipc_message out = { .type = MSG_CONSOLE_WRITE, .size = len, .data = text };
syscall(SYS_IPC_SEND, DISPLAY_SERVICE_ID, &out, 0);

// request input (blocking)
struct ipc_message req = { .type = MSG_CONSOLE_READ, .size = 0, .data = NULL };
syscall(SYS_IPC_SEND, DISPLAY_SERVICE_ID, &req, 0);
// then call SYS_IPC_RECEIVE to get response (or be notified via your event model)
```

Notes:
- The exact syscall numbers, argument conventions, and capability model depend
    on your kernel ABI; adapt the examples to match `loader.h` and your syscall
    interface.
- For performance, consider batch writes and a small ring-buffer protocol
    between terminal and display.
- Signal/interrupt forwarding: kernel should map physical input interrupts to
    display/input service events (e.g., keypresses) so the terminal receives them
    via IPC.


你知道我要你干啥吧 (See the attached content in the user message for the original text.)
