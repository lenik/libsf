#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_echo(int argc, char** argv) {
    // argv[0] is command name, start from argv[1]
    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            if (i > 1) printf(" ");
            printf("%s", argv[i]);
        }
        printf("\n");
    } else {
        printf("\n");
    }
    return 0;
}

static const char* echo_aliases[] = { "e", NULL };

const CommandDescriptor cmd_echo_desc = {
    .name = "echo",
    .aliases = echo_aliases,
    .min_prefix_len = 2,
    .description = "Print text",
    .usage = "echo <text>",
    .help_text = "Prints the specified text to stdout.\n  Example: echo Hello World",
    .execute = cmd_echo
};

