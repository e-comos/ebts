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
#include "user.h"
#include "../utils/memory.h"
#include "../utils/string.h"

#define MAX_COMMANDS 250
static command_entry_t command_registry[MAX_COMMANDS];
static int command_count = 0;

void command_system_init(void) {
    command_count = 0;
    printf("Command systems inited\n");
}

void command_system_cleanup(void) {
    command_count = 0;
}

int command_register(const char* command_name, command_handler_t command_function, 
                     const char* command_describe, const char* command_help){
    if (command_count>=MAX_COMMANDS){
        printf("COMMAND (%s) CANNOT REGISTER!BECAUSE TOO MANY COMMANDS", command_name);
        return COMMAND_REGISTRY_FULL; // I want to return 18 but something do not like me to return 18.Fuck C rules , well , maybe one day three-body will come to earth.
    }
    strncpy(command_registry[command_count].command_name, command_name, 49);
    command_registry[command_count].command_name[49] = '\0';
    command_registry[command_count].command_function = command_function;
    strncpy(command_registry[command_count].command_describe, command_describe, 69);
    command_registry[command_count].command_describe[69] = '\0';
    strncpy(command_registry[command_count].command_help, command_help, 104);
    command_registry[command_count].command_help[104] = '\0';

    command_count++;
    return COMMAND_SUCCESS;
}

error_code_t command_execute(shell_state_t* shell, const char* input) {
    if (strcmp(input, "whoami") == 0) {
        return cmd_whoami(shell, 0, NULL);
    } else if (strcmp(input, "users") == 0) {
        return cmd_users(shell, 0, NULL);
    } else if (strncmp(input, "switch ", 7) == 0) {
        char* username = (char*)input + 7;
        char* args[] = {"switch", username};
        return cmd_switch(shell, 2, args);
    }
    printf("Command: %s\n", input);
    return EC_SUCCESS;
}

error_code_t cmd_whoami(shell_state_t* shell, int argc, char* argv[]) {
    (void)shell; (void)argc; (void)argv;
    printf("%s\n", user_get_current());
    return EC_SUCCESS;
}

error_code_t cmd_users(shell_state_t* shell, int argc, char* argv[]) {
    (void)shell; (void)argc; (void)argv;
    user_list_all();
    return EC_SUCCESS;
}

error_code_t cmd_switch(shell_state_t* shell, int argc, char* argv[]) {
    (void)shell;
    if (argc < 2) {
        printf("Usage: switch <username>\n");
        return EC_ERROR;
    }
    
    if (user_switch(argv[1]) == EC_SUCCESS) {
        printf("Switched to user: %s\n", argv[1]);
        return EC_SUCCESS;
    } else {
        printf("User '%s' not found\n", argv[1]);
        return EC_ERROR;
    }
}

