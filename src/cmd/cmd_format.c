#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_format(const char* args) {
    (void)args;
    logmesg("Executing 'format' command");
    logmesg_fmt("Formatting drive: %s\n", current_path);
    printf("Formatting drive %s...\n", current_path);
    int result = sfx_format(current_path);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive: %s (error code: %d, %s)\n", 
            current_path, result, getErrorName(result));
        return -1;
    }
    logmesg_fmt("Successfully formatted drive: %s\n", current_path);
    printf("Drive formatted successfully\n");
    return 0;
}

static const char* format_aliases[] = { "f", NULL };

const CommandDescriptor cmd_format_desc = {
    .name = "format",
    .aliases = format_aliases,
    .min_prefix_len = 2,
    .description = "Format the drive",
    .usage = "format",
    .help_text = "Formats the current drive partition.\n  WARNING: This will erase all data on the partition!",
    .execute = cmd_format
};

