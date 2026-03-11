#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_echoli(int argc, char** argv) {
    // argv[0] is command name, start from argv[1]
    int word_num = 0;
    for (int i = 1; i < argc; i++) {
        printf("%d) %s.\n", word_num++, argv[i]);
    }
    return 0;
}

const CommandDescriptor cmd_echoli_desc = {
    .name = "echoli",
    .aliases = NULL,
    .min_prefix_len = 4,
    .description = "Echo with line items (numbered list)",
    .usage = "echoli <text>",
    .help_text = "Prints text with a prefix and then a numbered list of each word.\n  Example: echoli Hello World",
    .execute = cmd_echoli
};

