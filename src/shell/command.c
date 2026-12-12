/**
 * ebts - E-comOS Basic Terminal Shell
 * Copyright (C) 2025,2026 Saladin5101
 */
#include "command.h"
#include "shell.h"
#include "console.h"
#include <string.h>

#include <slfd.h>

#define MAX_COMMANDS 64
static command_entry_t command_registry[MAX_COMMANDS];
static int command_count = 0;

void command_system_init(void)  { command_count = 0; }
void command_system_cleanup(void) { command_count = 0; }

int command_register(const char *name, command_handler_t fn,
                     const char *desc, const char *help) {
    if (command_count >= MAX_COMMANDS) return -1;
    strncpy(command_registry[command_count].command_name, name, 49);
    command_registry[command_count].command_function = fn;
    strncpy(command_registry[command_count].command_describe, desc ? desc : "", 69);
    strncpy(command_registry[command_count].command_help,    help ? help : "", 104);
    command_count++;
    return 0;
}

/* Parse input into argv, return argc */
static int parse_args(char *buf, char *argv[], int max_argc) {
    int argc = 0;
    char *p = buf;
    while (*p && argc < max_argc) {
        while (*p == ' ') p++;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
        if (*p) *p++ = '\0';
    }
    return argc;
}

error_code_t command_execute(shell_state_t *shell, const char *input) {
    char buf[MAX_INPUT_LENGTH];
    strncpy(buf, input, MAX_INPUT_LENGTH - 1);
    buf[MAX_INPUT_LENGTH - 1] = '\0';

    char *argv[MAX_COMMAND_ARGS];
    int argc = parse_args(buf, argv, MAX_COMMAND_ARGS);
    if (argc == 0) return EC_SUCCESS;

    for (int i = 0; i < command_count; i++) {
        if (strcmp(argv[0], command_registry[i].command_name) == 0)
            return command_registry[i].command_function(shell, argc, argv);
    }

    console_printf("Unknown command: %s\n", argv[0]);
    return EC_INVALID_COMMAND;
}

/* ------------------------------------------------------------------ */
/* 3S built-in commands                                                */
/* ------------------------------------------------------------------ */

error_code_t cmd_lookup(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    const char *path = (argc > 1) ? argv[1] : ".";
    fid_t dir = fs_opendir(path);
    if (dir < 0) { console_printf("lookup: cannot open %s\n", path); return EC_ERROR; }
    struct fs_dirent ent;
    while (fs_readdir(dir, &ent) > 0)
        console_printf("%s\n", ent.d_name);
    fs_closedir(dir);
    return EC_SUCCESS;
}

error_code_t cmd_goto(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: goto <path>\n"); return EC_ERROR; }
    if (godir(argv[1]) != 0) { console_printf("goto: %s: no such directory\n", argv[1]); return EC_ERROR; }
    return EC_SUCCESS;
}

error_code_t cmd_where(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell; (void)argc; (void)argv;
    char buf[256];
    if (getwd(buf, sizeof(buf)) == 0) console_printf("%s\n", buf);
    else console_print("where: error\n");
    return EC_SUCCESS;
}

error_code_t cmd_connect(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: connect <file...>\n"); return EC_ERROR; }
    for (int i = 1; i < argc; i++) {
        fid_t f = open("f", "r", argv[i]);
        if (f < 0) { console_printf("connect: %s: not found\n", argv[i]); continue; }
        char chunk[256];
        ssize_t n;
        while ((n = read("f", f, chunk, sizeof(chunk))) > 0)
            write("d", 1, chunk, (size_t)n);
        close("f", f);
    }
    return EC_SUCCESS;
}

error_code_t cmd_del(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: del <path>\n"); return EC_ERROR; }
    if (fs_unlink(argv[1]) != 0) { console_printf("del: %s: failed\n", argv[1]); return EC_ERROR; }
    return EC_SUCCESS;
}

error_code_t cmd_create_file(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: create.file <path>\n"); return EC_ERROR; }

    struct stat info;
    int result = stat(argv[1], &info);
    if (result == 0) {
        console_printf("create.file: %s: already exists\n", argv[1]);
        return EC_ERROR;
    }
    if (result != -ENOENT) {
        console_printf("create.file: %s: stat failed (%d)\n", argv[1], result);
        return EC_ERROR;
    }

    fid_t file = open("f", "w", argv[1]);
    if (file < 0) {
        console_printf("create.file: %s: create failed (%d)\n", argv[1], file);
        return EC_ERROR;
    }
    if (close("f", file) != 0) {
        console_printf("create.file: %s: close failed\n", argv[1]);
        return EC_ERROR;
    }
    console_printf("create.file: %s: created\n", argv[1]);
    return EC_SUCCESS;
}

error_code_t cmd_create_dir(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: create.dir <path>\n"); return EC_ERROR; }
    uint32_t attr = ULA_MAKE_ATTR(LV_GENERAL, LV_GENERAL, 0, ULA_TYPE_DIR);
    if (mkdir(argv[1], attr) != 0) { console_printf("create.dir: %s: failed\n", argv[1]); return EC_ERROR; }
    console_printf("(create.dir %s: created)\n", argv[1]);
	return EC_SUCCESS;
}

error_code_t cmd_del_dir(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: del.dir <path>\n"); return EC_ERROR; }
    if (rmdir(argv[1]) != 0) { console_printf("del.dir: %s: failed\n", argv[1]); return EC_ERROR; }
    return EC_SUCCESS;
}

error_code_t cmd_pm(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc >= 3 && strcmp(argv[1], "kill") == 0) {
        int pid = 0;
        for (int i = 0; argv[2][i]; i++) pid = pid * 10 + (argv[2][i] - '0');
        uint32_t sig = (argc >= 4) ? (uint32_t)(argv[3][0] - '0') : PROCSIG_TERM;
        proc_signal_send((pid_t)pid, sig);
        console_printf("(pm kill %s: no kernel in dev build)\n", argv[2]);
        return EC_SUCCESS;
    }
    console_print("Usage: pm kill <PID> [signal]\n");
    return EC_SUCCESS;
}

error_code_t cmd_sysinfo(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell; (void)argc; (void)argv;
    struct utsname u = {0};
    /* sys_info_sys via syscall 21 */
    extern long syscall(long, ...);
    syscall(21, (long)&u, 0, 0, 0, 0, 0);
    console_printf("%s %s %s\n", u.sysname, u.release, u.machine);
    return EC_SUCCESS;
}

error_code_t cmd_whoami(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell; (void)argc; (void)argv;
    int lvl = whoami();
    const char *names[] = {"root", "user", "restricted", "service"};
    console_printf("%s\n", (lvl >= 0 && lvl <= 3) ? names[lvl] : "unknown");
    return EC_SUCCESS;
}

error_code_t cmd_info_of(shell_state_t *shell, int argc, char *argv[]) {
    (void)shell;
    if (argc < 2) { console_print("Usage: info-of <command>\n"); return EC_ERROR; }
    for (int i = 0; i < command_count; i++) {
        if (strcmp(argv[1], command_registry[i].command_name) == 0) {
            console_printf("%s\n", command_registry[i].command_help);
            return EC_SUCCESS;
        }
    }
    console_printf("info-of: %s: not found\n", argv[1]);
    return EC_ERROR;
}
