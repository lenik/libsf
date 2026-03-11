#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_println(int argc, char** argv) {
    // argv[0] is command name, start from argv[1]
    if (argc > 1) {
        // Print each word on a new line
        for (int i = 1; i < argc; i++) {
            printf("%s\n", argv[i]);
        }
    } else {
        printf("\n");
    }
    return 0;
}

const CommandDescriptor cmd_println_desc = {
    .name = "println",
    .aliases = NULL,
    .min_prefix_len = 4,
    .description = "Print each word on a new line",
    .usage = "println <text>",
    .help_text = "Prints each word on a separate line.\n  Example: println Hello World",
    .execute = cmd_println
};

