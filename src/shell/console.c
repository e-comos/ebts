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
#define KBD_SERVICE_PID      3
#define MSG_CONSOLE_WRITE    1
/* Must not collide with the display driver's message numbers
 * (1 = WRITE, 2 = CLEAR, 3 = WRITE_CELLS, 4 = READY, 5 = FAILED): using 2
 * here meant every console_readline() cleared the screen. */
#define MSG_CONSOLE_READ     6

#define SYS_THREAD_YIELD     3

/* Screen management constants */
#define SCREEN_WIDTH         80
#define SCREEN_HEIGHT        25
#define MAX_LINES_BEFORE_CLEAR 20

/* ebts has no syscall header of its own, so wrap the yield syscall here. */
static void console_yield(void) {
    __asm__ volatile("syscall" : : "a"((long)SYS_THREAD_YIELD)
                     : "rcx", "r11", "memory");
}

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

/* Send the whole string as a single IPC message, using the same hand-written
 * syscall that console_putchar() uses.
 *
 * Two earlier variants were tried and both failed: going through eclib's
 * ipc_send_msg() the message never reached the display driver at all, and
 * sending one character at a time got only the first character through.
 * One multi-byte message is the shape that is known to work (each hello
 * character travels as a single-byte message). */
void console_print(const char *str) {
    if (!str) return;

    ipc_message_t msg = {0};
    size_t len = 0;

    while (str[len] && len < IPC_MAX_DATA_SIZE) {
        msg.data[len] = (uint8_t)str[len];
        len++;
    }
    if (len == 0) return;

    msg.type = MSG_CONSOLE_WRITE;
    msg.target = DISPLAY_SERVICE_PID;
    msg.size = (uint32_t)len;

    long ret;
    __asm__ volatile (
        "syscall"
        : "=a"(ret)
        : "a"(1L),
          "D"((long)DISPLAY_SERVICE_PID),
          "S"((long)&msg),
          "d"(0L)
        : "rcx", "r11", "memory"
    );
    (void)ret;

    console_yield();
}

char *console_readline(char *buf, int len) {
    if (!buf || len <= 0) return 0;
    
    static int line_count = 0;
    static int cursor_x = 0;
    static int cursor_y = 0;
    
    int i = 0;
    ipc_message_t *resp = malloc(sizeof(ipc_message_t));
    if (!resp) return 0;
    
    /* Check if we need to clear screen due to too many lines */
    if (line_count >= MAX_LINES_BEFORE_CLEAR) {
        console_clear();
        line_count = 0;
        cursor_x = 0;
        cursor_y = 0;
    }
    
    while (i < len - 1) {
        memset(resp, 0, sizeof(ipc_message_t));
        ipc_send_msg(MSG_CONSOLE_READ, 0, KBD_SERVICE_PID, 0, 0);
        if (ipc_receive_msg(resp, -1) != 0 || resp->size == 0) {
            if (i == 0) { free(resp); return 0; }
            break;
        }
        
        char c = (char)resp->data[0];
        
        if (c == '\n' || c == '\r') {
            /* Handle Enter key */
            ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 1, "\n");
            cursor_x = 0;
            cursor_y++;
            line_count++;
            
            /* Check if we're at the bottom of the screen */
            if (cursor_y >= SCREEN_HEIGHT) {
                console_clear();
                cursor_x = 0;
                cursor_y = 0;
                line_count = 0;
            }
            break;
        }
        
        if (c == '\b' || c == 127) {
            /* Handle Backspace */
            if (i > 0) {
                i--;
                ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 3, "\b \b");
                cursor_x--;
                if (cursor_x < 0) {
                    cursor_x = SCREEN_WIDTH - 1;
                    cursor_y--;
                    if (cursor_y < 0) cursor_y = 0;
                }
            }
            continue;
        }
        
        /* Handle regular character input */
        if (c >= 32 && c <= 126) {  /* Printable ASCII characters */
            buf[i++] = c;
            ipc_send_msg(MSG_CONSOLE_WRITE, 0, DISPLAY_SERVICE_PID, 1, &c);
            
            /* Update cursor position */
            cursor_x++;
            if (cursor_x >= SCREEN_WIDTH) {
                cursor_x = 0;
                cursor_y++;
                
                /* Check if we need to clear screen */
                if (cursor_y >= SCREEN_HEIGHT) {
                    console_clear();
                    cursor_x = 0;
                    cursor_y = 0;
                    line_count = 0;
                }
            }
        }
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

void console_clear(void) {
    ipc_send_msg(2, 0, DISPLAY_SERVICE_PID, 0, 0); /* CLEAR message type */
    console_yield();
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
