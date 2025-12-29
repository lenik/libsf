#include "sf-cmd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int cmd_mktemp(const char* args) {
    int create_dir = 0;
    char* prefix = NULL;
    char* suffix = NULL;
    
    if (args && strlen(args) > 0) {
        char args_copy[512];
        strncpy(args_copy, args, sizeof(args_copy) - 1);
        args_copy[sizeof(args_copy) - 1] = '\0';
        
        // Parse arguments
        char* token = strtok(args_copy, " ");
        while (token) {
            if (strcmp(token, "-d") == 0) {
                create_dir = 1;
            } else if (!prefix) {
                prefix = token;
            } else if (!suffix) {
                suffix = token;
            }
            token = strtok(NULL, " ");
        }
    }
    
    if (create_dir) {
        char* temp_dir = sfx_createTempDir(prefix, suffix);
        if (temp_dir) {
            printf("%s\n", temp_dir);
            free(temp_dir);
            return 0;
        }
        fprintf(stderr, "Failed to create temp directory\n");
        return -1;
    } else {
        char* temp_file = sfx_createTempFile(prefix, suffix);
        if (temp_file) {
            printf("%s\n", temp_file);
            free(temp_file);
            return 0;
        }
        fprintf(stderr, "Failed to create temp file\n");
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

