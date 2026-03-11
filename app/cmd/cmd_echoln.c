#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_echoln(int argc, char** argv) {
    // argv[0] is command name, start from argv[1]
    for (int i = 1; i < argc; i++) {
        printf("%s\n", argv[i]);
    }
    return 0;
}

const CommandDescriptor cmd_echoln_desc = {
    .name = "echoln",
    .aliases = NULL,
    .min_prefix_len = 4,
    .description = "Echo with each word on a new line",
    .usage = "echoln <text>",
    .help_text = "Prints text with a prefix and then each word on a separate line.\n  Example: echoln Hello World",
    .execute = cmd_echoln
};

