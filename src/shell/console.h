/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 *
 * console.h - IPC-based console I/O for E-comOS target
 * On dev build these are thin wrappers around stdio.
 */
#ifndef EBTS_CONSOLE_H
#define EBTS_CONSOLE_H

#include "../config.h"
#include <stddef.h>

/* Write a null-terminated string to the console */
void console_print(const char* str);

/* Write a single character */
void console_putchar(char c);

/* Read a line into buf (at most len-1 chars + NUL). Returns buf or NULL on EOF. */
char* console_readline(char* buf, int len);

/* printf-style formatted output (supports %s %d %c %%) */
void console_printf(const char* fmt, ...);

/* Clear the screen */
void console_clear(void);

#endif /* EBTS_CONSOLE_H */
