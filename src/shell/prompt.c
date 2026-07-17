/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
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
#include "command.h"
#include "../utils/string.h"
#include <stdio.h>
#include <string.h>

/*
 * Pipe execution: on E-comOS target, this will use IPC syscalls.
 * For now (dev build), commands are executed serially in-process.
 * TODO: replace with SYS_IPC_SEND/SYS_IPC_RECEIVE when kernel IPC is ready.
 */
error_code_t command_execute_pipe(shell_state_t* shell, const char* input, char* pipe_pos) {
    char left_cmd[256];
    char right_cmd[256];

    int left_len = pipe_pos - input;
    strncpy(left_cmd, input, left_len);
    left_cmd[left_len] = '\0';
    strcpy(right_cmd, pipe_pos + 4);

    trim(left_cmd);
    trim(right_cmd);

    error_code_t result = command_execute(shell, left_cmd);
    if (result != EC_SUCCESS) return result;

    return command_execute(shell, right_cmd);
}
