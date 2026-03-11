#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_mkdir(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: md <directory> or mkdir <directory> [directory2] ...\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    int error_count = 0;
    // Process each directory (argv[0] is command name, start from argv[1])
    for (int i = 1; i < argc; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        loglog_fmt("Creating directory: %s", full_path);
        int result = sfx_newDir(config, full_path);
        if (result != 0) {
            logerror_fmt("Failed to create directory: %s (error code: %d, %s)", 
                argv[i], result, getErrorName(result));
            error_count++;
        } else {
            loginfo_fmt("Created directory: %s", argv[i]);
            printf("Created directory: %s\n", argv[i]);
        }
    }
    return (error_count > 0) ? -1 : 0;
}

static const char* mkdir_aliases[] = { "md", NULL };

const CommandDescriptor cmd_mkdir_desc = {
    .name = "mkdir",
    .aliases = mkdir_aliases,
    .min_prefix_len = 2,
    .description = "Create directory",
    .usage = "md <directory> or mkdir <directory>",
    .help_text = "Creates a new directory.\n  Example: md /home/test or mkdir testdir",
    .execute = cmd_mkdir
};

