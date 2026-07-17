/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 */
#include "console.h"
#include <stdarg.h>

#ifdef ECOMOS_BUILD
/* ------------------------------------------------------------------ */
/*  Bare-metal IPC console                                             */
/* ------------------------------------------------------------------ */
#include <eclib/ipc_message.h>
#include <eclib/utils.h>

/* Well-known display service PID (agreed with init-service / kernel) */
#define DISPLAY_SERVICE_PID  2

#define MSG_CONSOLE_WRITE  1
#define MSG_CONSOLE_READ   2

/* Raw E-comOS syscall wrapper (int $0x80, i386 ABI) */
static inline long _syscall3(long num, long a, long b, long c) {
    long ret;
    __asm__ volatile (
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(a), "c"(b), "d"(c)
        : "memory"
    );
    return ret;
}

#define SYS_IPC_SEND    1
#define SYS_IPC_RECEIVE 2

static void ipc_write(const char* buf, size_t len) {
    if (!buf || len == 0) return;
    /* Send in 256-byte chunks (ipc_message_t.data size) */
    while (len > 0) {
        size_t chunk = (len > 256) ? 256 : len;
        ipc_message_t msg;
        msg.type         = MSG_CONSOLE_WRITE;
        msg.sender_pid   = 0;
        msg.receiver_pid = DISPLAY_SERVICE_PID;
        msg.data_len     = (uint32_t)chunk;
        msg.flags        = 0;
        msg.timestamp    = 0;
        eclib_memcpy(msg.data, buf, chunk);
        _syscall3(SYS_IPC_SEND, (long)&msg, 0, 0);
        buf += chunk;
        len -= chunk;
    }
}

static int ipc_read_char(void) {
    ipc_message_t req;
    req.type         = MSG_CONSOLE_READ;
    req.sender_pid   = 0;
    req.receiver_pid = DISPLAY_SERVICE_PID;
    req.data_len     = 0;
    req.flags        = 0;
    req.timestamp    = 0;
    _syscall3(SYS_IPC_SEND, (long)&req, 0, 0);

    ipc_message_t resp;
    _syscall3(SYS_IPC_RECEIVE, (long)&resp, 0, 0);
    if (resp.data_len == 0) return -1;
    return (unsigned char)resp.data[0];
}

void console_putchar(char c) {
    ipc_write(&c, 1);
}

void console_print(const char* str) {
    if (!str) return;
    size_t len = eclib_strlen(str);
    ipc_write(str, len);
}

char* console_readline(char* buf, int len) {
    if (!buf || len <= 0) return 0;
    int i = 0;
    while (i < len - 1) {
        int c = ipc_read_char();
        if (c < 0) { if (i == 0) return 0; break; }
        if (c == '\n' || c == '\r') {
            ipc_write("\n", 1);
            break;
        }
        if (c == '\b' || c == 127) {
            if (i > 0) { i--; ipc_write("\b \b", 3); }
            continue;
        }
        buf[i++] = (char)c;
        ipc_write((char*)&c, 1); /* echo */
    }
    buf[i] = '\0';
    return buf;
}

#else
/* ------------------------------------------------------------------ */
/*  Dev build: thin stdio wrappers                                     */
/* ------------------------------------------------------------------ */
#include <stdio.h>

void console_putchar(char c) { putchar(c); }
void console_print(const char* str) { if (str) fputs(str, stdout); }

char* console_readline(char* buf, int len) {
    if (!fgets(buf, len, stdin)) return 0;
    /* strip trailing newline */
    int i = 0;
    while (buf[i] && buf[i] != '\n') i++;
    buf[i] = '\0';
    return buf;
}

#endif /* ECOMOS_BUILD */

/* ------------------------------------------------------------------ */
/*  console_printf: shared implementation (uses console_putchar)       */
/* ------------------------------------------------------------------ */
static void _print_uint(unsigned int v) {
    char tmp[12];
    int i = 0;
    if (v == 0) { console_putchar('0'); return; }
    while (v) { tmp[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) console_putchar(tmp[--i]);
}

void console_printf(const char* fmt, ...) {
    if (!fmt) return;
    va_list ap;
    va_start(ap, fmt);
    while (*fmt) {
        if (*fmt != '%') { console_putchar(*fmt++); continue; }
        fmt++;
        switch (*fmt) {
        case 's': {
            const char* s = va_arg(ap, const char*);
            if (s) console_print(s); else console_print("(null)");
            break;
        }
        case 'd': {
            int v = va_arg(ap, int);
            if (v < 0) { console_putchar('-'); _print_uint((unsigned int)-v); }
            else _print_uint((unsigned int)v);
            break;
        }
        case 'u': _print_uint(va_arg(ap, unsigned int)); break;
        case 'c': console_putchar((char)va_arg(ap, int)); break;
        case '%': console_putchar('%'); break;
        default:  console_putchar('%'); console_putchar(*fmt); break;
        }
        fmt++;
    }
    va_end(ap);
}
