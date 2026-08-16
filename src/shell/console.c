/**
* ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 Saladin5101
 */
#include "console.h"
#include <stdarg.h>
#include <stdlib.h>
#include <slfd.h>
#include <string.h>

#define DISPLAY_SERVICE_PID  2
#define MSG_CONSOLE_WRITE    1
#define MSG_CONSOLE_READ     2

void console_putchar(char c) {
    ipc_message_t msg = {0};
    msg.type = MSG_CONSOLE_WRITE;
    msg.target = DISPLAY_SERVICE_PID;
    msg.size = 1;
    msg.data[0] = c;

    long ret;
    register long r10 __asm__("r10") = 0;
    register long r8  __asm__("r8")  = 0;
    register long r9  __asm__("r9")  = 0;
    __asm__ volatile (
        "syscall"
        : "=a"(ret)
        : "a"(1L),
          "D"((long)DISPLAY_SERVICE_PID),
          "S"((long)&msg),
          "d"(0L),
          "r"(r10),
          "r"(r8),
          "r"(r9)
        : "rcx", "r11", "memory"
    );
    (void)ret;
}

void console_print(const char *str) {
    if (!str) return;
    size_t len = 0;
    while (str[len]) len++;
    size_t off = 0;
    while (off < len) {
        size_t chunk = len - off;
        if (chunk > IPC_MAX_DATA_SIZE) chunk = IPC_MAX_DATA_SIZE;
        ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID,
                     (uint32_t)chunk, str + off);
        off += chunk;
    }
}

char *console_readline(char *buf, int len) {
    if (!buf || len <= 0) return 0;
    int i = 0;
    ipc_message_t *resp = malloc(sizeof(ipc_message_t));
    if (!resp) return 0;
    while (i < len - 1) {
        memset(resp, 0, sizeof(ipc_message_t));
        ipc_send_msg(MSG_CONSOLE_READ, 0, DISPLAY_SERVICE_PID, 0, 0);
        if (ipc_receive_msg(resp, -1) != 0 || resp->size == 0) {
            if (i == 0) { free(resp); return 0; }
            break;
        }
        char c = (char)resp->data[0];
        if (c == '\n' || c == '\r') {
            ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 1, "\n");
            break;
        }
        if (c == '\b' || c == 127) {
            if (i > 0) { i--; ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 3, "\b \b"); }
            continue;
        }
        buf[i++] = c;
        ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 1, &c);
    }
    free(resp);
    buf[i] = '\0';
    return buf;
}

static void _print_uint(unsigned int v) {
    char tmp[12];
    int i = 0;
    if (v == 0) { console_putchar('0'); return; }
    while (v) { tmp[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) console_putchar(tmp[--i]);
}

void console_printf(const char *fmt, ...) {
    if (!fmt) return;
    va_list ap;
    va_start(ap, fmt);
    while (*fmt) {
        if (*fmt != '%') { console_putchar(*fmt++); continue; }
        fmt++;
        switch (*fmt) {
        case 's': { const char *s = va_arg(ap, const char *); console_print(s ? s : "(null)"); break; }
        case 'd': { int v = va_arg(ap, int); if (v < 0) { console_putchar('-'); _print_uint((unsigned)-v); } else _print_uint((unsigned)v); break; }
        case 'u': _print_uint(va_arg(ap, unsigned)); break;
        case 'c': console_putchar((char)va_arg(ap, int)); break;
        case '%': console_putchar('%'); break;
        default:  console_putchar('%'); console_putchar(*fmt); break;
        }
        fmt++;
    }
    va_end(ap);
}
