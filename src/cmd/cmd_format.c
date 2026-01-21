#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_format(int argc, char** argv) {
    drive_config *config = require_config();
    (void)argc;
    (void)argv;
    const char* current_path = get_workdir();
    loglog_fmt("Formatting drive: %s", current_path);
    printf("Formatting drive %s...\n", current_path);
    int result = sfx_format(config, current_path);
    if (result != 0) {
        logerror_fmt("Failed to format drive: %s (error code: %d, %s)",
            current_path, result, getErrorName(result));
        return -1;
    }
    loginfo_fmt("Formatted drive: %s", current_path);
    printf("Drive formatted successfully\n");
    return 0;
}

static const char* format_aliases[] = { NULL };

const CommandDescriptor cmd_format_desc = {
    .name = "format",
    .aliases = format_aliases,
    .min_prefix_len = 6,
    .description = "Format the drive",
    .usage = "format",
    .help_text = "Formats the current drive partition.\n  WARNING: This will erase all data on the partition!",
    .execute = cmd_format
};

