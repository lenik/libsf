#include "../sf-cmd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int cmd_mktemp(int argc, char** argv) {
    drive_config *config = require_config();
    
    int create_dir = 0;
    char* prefix = NULL;
    char* suffix = NULL;
    
    // Parse arguments (skip argv[0] which is command name)
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            create_dir = 1;
        } else if (!prefix) {
            prefix = argv[i];
        } else if (!suffix) {
            suffix = argv[i];
        }
    }
    
    if (create_dir) {
        char* temp_dir = sfx_createTempDir(config, prefix, suffix);
        if (temp_dir) {
            printf("%s\n", temp_dir);
            free(temp_dir);
            return 0;
        }
        logerror_fmt("Failed to create temp directory");
        return -1;
    } else {
        char* temp_file = sfx_createTempFile(config, prefix, suffix);
        if (temp_file) {
            printf("%s\n", temp_file);
            free(temp_file);
            return 0;
        }
        logerror_fmt("Failed to create temp file");
        return -1;
    }
}

static const char* mktemp_aliases[] = { NULL };

const CommandDescriptor cmd_mktemp_desc = {
    .name = "mktemp",
    .aliases = mktemp_aliases,
    .min_prefix_len = 4,
    .description = "Create temporary file or directory",
    .usage = "mktemp [-d] [prefix] [suffix]",
    .help_text = "Creates a temporary file or directory with a random name.\n  Options:\n    -d    Create a directory instead of a file\n  Example: mktemp /tmp/test- .tmp\n          mktemp -d /tmp/testdir-",
    .execute = cmd_mktemp
};

