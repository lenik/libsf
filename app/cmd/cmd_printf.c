#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

int cmd_printf(int argc, char** argv) {
    // argv[0] is command name, start from argv[1]
    if (argc > 1) {
        // Reconstruct the format string and arguments
        // Join all arguments with spaces to form the format string
        for (int i = 1; i < argc; i++) {
            if (i > 1) printf(" ");
            printf("%s", argv[i]);
        }
        // printf doesn't add newline by default
    }
    fflush(stdout);
    return 0;
}

const CommandDescriptor cmd_printf_desc = {
    .name = "printf",
    .aliases = NULL,
    .min_prefix_len = 3,
    .description = "Print formatted text",
    .usage = "printf <text>",
    .help_text = "Prints the specified text to stdout without a trailing newline.\n  Example: printf Hello World",
    .execute = cmd_printf
};

