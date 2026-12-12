/**
* ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 Saladin5101
 */
#include "console.h"
#include <stdarg.h>
#include <slfd.h>
#include <eclib/service_ids.h>
#include <eclib/service_protocol.h>
#include <string.h>

#define MSG_CONSOLE_WRITE    1
#define MSG_CONSOLE_CLEAR    2
/* Must not collide with the display driver's message numbers
 * (1 = WRITE, 2 = CLEAR, 3 = WRITE_CELLS, 4 = READY, 5 = FAILED): using 2
 * here meant every console_readline() cleared the screen. */
#define MSG_CONSOLE_READ     6
#define MSG_CONSOLE_INPUT    7

#define SYS_THREAD_YIELD     3

/* Screen management constants */
#define SCREEN_WIDTH         80
#define SCREEN_HEIGHT        25
#define MAX_LINES_BEFORE_CLEAR 20

static ipc_message_t console_message;
static uint32_t display_thread_id;
static uint32_t keyboard_thread_id;
static uint32_t next_sequence;

static uint32_t allocate_sequence(void)
{
	return __sync_add_and_fetch(&next_sequence, 1u);
}

/* ebts has no syscall header of its own, so wrap the yield syscall here. */
static void console_yield(void) {
    __asm__ volatile("syscall" : : "a"((long)SYS_THREAD_YIELD)
                     : "rcx", "r11", "memory");
}

static int send_console_message(uint32_t type, uint32_t target,
								uint32_t sequence, const void *data,
								uint32_t size)
{
	if (size > IPC_MAX_DATA_SIZE || (size && !data))
		return -1;
	memset(&console_message, 0, sizeof(console_message));
	console_message.type = type;
	console_message.target = target;
	console_message.sequence = sequence;
	console_message.size = size;
	if (size)
		memcpy(console_message.data, data, size);
	return sys_ipc_send(target, &console_message);
}

static int lookup_service(uint32_t service_id, uint32_t *thread_id)
{
	service_lookup_request_t request = { .service_id = service_id };
	uint32_t sequence = allocate_sequence();
	if (send_console_message(MSG_SERVICE_LOOKUP, INIT_SERVICE_THREAD_ID,
							 sequence, &request, sizeof(request)) != 0)
		return -1;
	for (;;) {
		if (sys_ipc_receive(&console_message) != 0)
			return -1;
		if (console_message.type != MSG_SERVICE_LOOKUP ||
			console_message.source != INIT_SERVICE_THREAD_ID ||
			console_message.sequence != sequence ||
			console_message.size < sizeof(service_lookup_reply_t))
			continue;
		service_lookup_reply_t reply;
		memcpy(&reply, console_message.data, sizeof(reply));
		if (reply.result < 0 || !reply.thread_id)
			return -1;
		*thread_id = reply.thread_id;
		return 0;
	}
}

static int ensure_console_services(void)
{
	if (!display_thread_id &&
		lookup_service(SERVICE_VGA_DISPLAY, &display_thread_id) != 0)
		return -1;
	if (!keyboard_thread_id &&
		lookup_service(SERVICE_KEYBOARD_INPUT, &keyboard_thread_id) != 0)
		return -1;
	return 0;
}

void console_putchar(char c) {
	if (ensure_console_services() != 0)
		return;
	(void)send_console_message(MSG_CONSOLE_WRITE, display_thread_id, 0,
							   &c, 1u);
}

/* Batch output into one IPC message to reduce syscall overhead. */
void console_print(const char *str) {
	if (!str || ensure_console_services() != 0)
		return;
	size_t len = 0;
	while (str[len] && len < IPC_MAX_DATA_SIZE)
		len++;
	if (len)
		(void)send_console_message(MSG_CONSOLE_WRITE, display_thread_id, 0,
								   str, (uint32_t)len);
	console_yield();
}

char *console_readline(char *buf, int len) {
    if (!buf || len <= 0) return 0;
    
    static int line_count = 0;
    static int cursor_x = 0;
    static int cursor_y = 0;
    
    int i = 0;
    if (ensure_console_services() != 0)
        return 0;
    
    /* Check if we need to clear screen due to too many lines */
    if (line_count >= MAX_LINES_BEFORE_CLEAR) {
        console_clear();
        line_count = 0;
        cursor_x = 0;
        cursor_y = 0;
    }
    
    while (i < len - 1) {
        uint32_t sequence = allocate_sequence();
        if (send_console_message(MSG_CONSOLE_READ, keyboard_thread_id,
                                 sequence, 0, 0) != 0 ||
            sys_ipc_receive(&console_message) != 0 ||
            console_message.type != MSG_CONSOLE_INPUT ||
            console_message.source != keyboard_thread_id ||
            console_message.sequence != sequence ||
            console_message.size == 0) {
            if (i == 0)
                return 0;
            break;
        }
        
        char c = (char)console_message.data[0];
        
        if (c == '\n' || c == '\r') {
            /* Handle Enter key */
            (void)send_console_message(MSG_CONSOLE_WRITE, display_thread_id,
                                       0, "\n", 1u);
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
                (void)send_console_message(MSG_CONSOLE_WRITE,
                                           display_thread_id, 0, "\b \b", 3u);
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
            (void)send_console_message(MSG_CONSOLE_WRITE, display_thread_id,
                                       0, &c, 1u);
            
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
    if (ensure_console_services() == 0)
        (void)send_console_message(MSG_CONSOLE_CLEAR, display_thread_id,
                                   0, 0, 0);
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
