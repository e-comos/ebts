#include "shell.h"
#include "command.h"
#include "commandbox.h"
#include "console.h"
#include "user.h"
#include <string.h>

static shell_state_t shell_state;

void shell_init(void) {
    shell_state.running = 1;
    user_system_init();
    command_system_init();
    commandbox_init();
    user_prompt_login();
}

void shell_run(void) {
    char input[MAX_INPUT_LENGTH];
    while (shell_state.running) {
        shell_print_prompt(&shell_state);
        if (!console_readline(input, sizeof(input))) {
            shell_state.running = 0;
            break;
        }
        if (strlen(input) > 0) {
            if (strcmp(input, "exit") == 0) {
                shell_state.running = 0;
            } else {
                command_execute(&shell_state, input);
            }
        }
    }
}

void shell_cleanup(void) {
    commandbox_cleanup();
    command_system_cleanup();
}

void shell_print_prompt(shell_state_t *shell) {
    (void)shell;
    console_print("ebts-1.0 > ");
}

char *shell_read_input(void) {
    static char buf[MAX_INPUT_LENGTH];
    return console_readline(buf, sizeof(buf));
}
