#include "commandbox.h"
#include "command.h"
#include "console.h"
#include <string.h>

void commandbox_init(void) {
    commandbox_load_commands();
}

void commandbox_cleanup(void) {
}

error_code_t commandbox_execute_external(const char *cmd_line) {
    console_printf("Unknown command: %s\n", cmd_line);
    return EC_ERROR;
}

error_code_t commandbox_load_commands(void) {
    command_register("lookup", cmd_lookup, "List directory contents", "Usage: lookup [path]");
    command_register("goto", cmd_goto, "Change directory", "Usage: goto <path>");
    command_register("where", cmd_where, "Print current directory", "Usage: where");
    command_register("create.dir", cmd_create_dir, "Create directory", "Usage: create.dir <path>");
    command_register("create.file", cmd_create_file, "Create an empty file", "Usage: create.file <path>");
    command_register("del.dir", cmd_del_dir, "Remove empty directory", "Usage: del.dir <path>");
    command_register("del", cmd_del, "Remove file/link", "Usage: del <path>");
    command_register("connect", cmd_connect, "Concatenate files to stdout", "Usage: connect <file...>");
    command_register("pm", cmd_pm, "Process management", "Usage: pm kill <PID> [signal]");
    command_register("sysinfo", cmd_sysinfo, "System information", "Usage: sysinfo");
    command_register("whoami", cmd_whoami, "Show current ULA level", "Usage: whoami");
    command_register("info-of", cmd_info_of, "Manual page", "Usage: info-of <command>");
    return EC_SUCCESS;
}