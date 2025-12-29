#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_mkdir(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: md <directory> or mkdir <directory>\n");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), args);
    loglog_fmt("Creating directory: %s", full_path);
    int result = sfx_newDir(full_path);
    if (result != 0) {
        logerror_fmt("Failed to create directory: %s (error code: %d, %s)", 
            args, result, getErrorName(result));
        return -1;
    }
    loginfo_fmt("Created directory: %s", args);
    printf("Created directory: %s\n", args);
    return 0;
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

