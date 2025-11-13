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
#ifndef COMMAND_H
#define COMMAND_H

#include "../config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMMAND_REGISTRY_FULL 18
#define COMMAND_SUCCESS 0

typedef struct shell_state shell_state_t;
typedef error_code_t (*command_handler_t)(shell_state_t* shell, int argc, char* argv[]);

/* 
    ERROR CODES
    GENERAL ERRORS
    0x01 ~ 0x10 
*/
#define COMMAND_NOT_FOUND 0x01
#define COMMAND_NOT_SUPPORT 0x02
#define COMMAND_INVALID_ARGUMENT 0x03
#define COMMAND_NEED_OLD_VERSION 0x04
#define COMMNAD_NOT_ALLOW_ASCLL 0x05
#define COMMAND_NAME_IS_TOO_LONG 0x06
#define COMMAND_INFO_IS_TOO_LONG 0x07
#define COMMAND_HELP_IS_NONE 0x08
#define COMMAND_VERSION_MUST_TO_BE_A_INT_OR_FLOAT_OR_CHAR 0x09
#define OTHER_GENERAL_UNKOWN_ERROR 0x10
/*
    COMMAND REGISTER ERRORS
    1 ~ 20
*/
#define COMMAND_NAME_IS_TOO_LONG_IN_REGISTER 1
#define COMMAND_NAME_IS_NONE_IN_REGISTER 2
#define COMMAND_FUNCTION_IS_NONE_IN_REGISTER 3
#define FOUD_SAME_COMMAND_IN_REGISTER 4
#define COMMAND_INFO_IS_TOO_LONG_IN_REGISTER 5
#define COMMAND_HELP_IS_NONE_IN_REGISTER 5
// Keep
#define COMMAND_VERSION_MUST_TO_BE_A_INT_OR_FLOAT_OR_CHAR_IN_REGISTER 8
#define COMMAND_REGISTRY_FULL 9
/*
    SUCCESS 0  
*/
#define COMMAND_SUCCESS 0

typedef struct command_entry{
    char command_name[50];
    command_handler_t command_function;
    char command_describe[70];
    char command_help[105];
    char command_info [1000];
    float command_version;
} command_entry_t;

// Command systems API
void command_system_init(void);
void command_system_cleanup(void);
error_code_t command_execute(shell_state_t* shell, const char* input);
command_entry_t* command_find(const char* name);
int command_register(const char* command_name, command_handler_t command_function, 
                     const char* command_describe, const char* command_help);
void command_list_all(void);

// Command declaration
error_code_t cmd_move(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_saw(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_lookat(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_where(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_help(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_exit(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_clear(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_license(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_switch(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_whoami(shell_state_t* shell, int argc, char* argv[]);
error_code_t cmd_users(shell_state_t* shell, int argc, char* argv[]);

#endif /* COMMAND_H */