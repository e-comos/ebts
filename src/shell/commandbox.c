/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025 E-comOS Project
 */
#include "commandbox.h"
#include "command.h"
#include "object.h"
#include "console.h"
#include "../utils/heap.h"
#include <string.h>
#ifdef ECOMOS_BUILD
#include <eclib/utils.h>
#define snprintf eclib_snprintf
#else
#include <stdio.h>
#include <stdlib.h>
#endif

#ifdef ECOMOS_BUILD
#define COMMANDBOX_PATH "/system/commandbox/bin/commands"
#else
#define COMMANDBOX_PATH "commandbox/bin/commands"
#endif

static const char* external_commands[] = {
    "lookup", "saw", "del", "copy", "goto", "info-of", "output", NULL
};

void commandbox_init(void) {
    console_print("CommandBox library loaded\n");
    commandbox_load_commands();
}

void commandbox_cleanup(void) {
    // Cleanup commandbox resources
}

error_code_t commandbox_execute_external(const char* cmd_line) {
#ifdef ECOMOS_BUILD
    /* On E-comOS: send command to commandbox service via IPC */
    (void)cmd_line;
    /* TODO: IPC to commandbox service when it is available */
    console_print("External commands not yet available\n");
    return EC_ERROR;
#else
    char command[512];
    char* cmd_copy = ebts_malloc(strlen(cmd_line) + 1);
    if (!cmd_copy) return EC_ERROR;
    strcpy(cmd_copy, cmd_line);
    char* cmd_name = strtok(cmd_copy, " ");
    char* args = strtok(NULL, "");
    
    if (args) {
        snprintf(command, sizeof(command), "%s/%s %s", COMMANDBOX_PATH, cmd_name, args);
    } else {
        snprintf(command, sizeof(command), "%s/%s", COMMANDBOX_PATH, cmd_name);
    }
    
    int result = system(command);
    ebts_free(cmd_copy);
    return (result == 0) ? EC_SUCCESS : EC_ERROR;
#endif
}

error_code_t commandbox_load_commands(void) {
    // Register built-in shell commands
    command_register("whoami", cmd_whoami, "Show current user", "Usage: whoami");
    command_register("users", cmd_users, "List all users", "Usage: users");
    command_register("adduser", cmd_adduser, "Create new user", "Usage: adduser <username> [password]");  
    
    // Add all commands as FileObjects in commandbox folder
    object_t* commandbox = object_get_commandbox();
    if (commandbox) {
        // Built-in shell commands
        object_add_child(commandbox, object_create("whoami", OBJ_TYPE_FILE));
        object_add_child(commandbox, object_create("users", OBJ_TYPE_FILE));
        object_add_child(commandbox, object_create("switch", OBJ_TYPE_FILE));
        object_add_child(commandbox, object_create("adduser", OBJ_TYPE_FILE));
        
        // External commandbox commands
        for (int i = 0; external_commands[i]; i++) {
            object_add_child(commandbox, object_create(external_commands[i], OBJ_TYPE_FILE));
        }
    }
    
    return EC_SUCCESS;
}