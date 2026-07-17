/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 E-comOS Project
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "config.h"
#include "shell/shell.h"
#include "shell/console.h"

#ifdef ECOMOS_BUILD
#include <eclib/ipc_message.h>
#include <eclib/time.h>

#define SERVICE_SHELL 5

/* sys_getpid: kernel provides this; stub returns SERVICE_SHELL PID */
uint32_t sys_getpid(void) { return SERVICE_SHELL; }

__attribute__((section(".text.entry")))
void _start(void) {
    ipc_send_msg(0, 0, 0, sizeof("ebts_shell") - 1, "ebts_shell");
    console_printf("Welcome to ebts version 1.\n");
    console_printf("Last log in is on %u\n", (unsigned int)eclib_time(0));
    shell_init();
    shell_run();
    shell_cleanup();
    while (1) {}
}
#else
#include <stdio.h>
#include <time.h>

int main(void) {
    time_t now;
    struct tm *timeinfo;
    char timestr[64];

    time(&now);
    timeinfo = localtime(&now);
    strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M", timeinfo);

    printf("Welcome to ebts version 1.\n");
    printf("Last log in is on %s\n", timestr);

    shell_init();
    shell_run();
    shell_cleanup();

    return 0;
}
#endif
