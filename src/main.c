#include "config.h"
#include "shell/shell.h"
#include "shell/console.h"

int main(void) {
    shell_init();
    shell_run();
    shell_cleanup();
    return 0;
}
