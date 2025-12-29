#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_echo(int argc, char** argv) {
    if (argc > 0) {
        for (int i = 0; i < argc; i++) {
            if (i > 0) printf(" ");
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

