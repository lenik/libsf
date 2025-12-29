#include "sf-cmd.h"
#include <string.h>
#include <stdio.h>

int cmd_mv(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: mv <old_name> <new_name> or rename <old_name> <new_name>\n");
        return -1;
    }
    
    char args_copy[512];
    strncpy(args_copy, args, sizeof(args_copy) - 1);
    args_copy[sizeof(args_copy) - 1] = '\0';
    
    char* old_name = strtok(args_copy, " ");
    char* new_name = strtok(NULL, " ");
    
    if (!old_name || !new_name) {
        printf("Usage: mv <old_name> <new_name> or rename <old_name> <new_name>\n");
        return -1;
    }
    
    char old_path[MAX_PATH];
    char new_path[MAX_PATH];
    build_full_path(old_path, sizeof(old_path), old_name);
    build_full_path(new_path, sizeof(new_path), new_name);
    
    logmesg_fmt("Renaming file: %s to %s\n", old_path, new_path);
    printf("Renaming: %s -> %s\n", old_name, new_name);
    int result = sfx_rename(old_path, new_path);
    if (result != 0) {
        fprintf(stderr, "Failed to rename file: %s -> %s (error code: %d, %s)\n", 
            old_name, new_name, result, getErrorName(result));
        return -1;
    }
    logmesg_fmt("Successfully renamed file: %s to %s\n", old_name, new_name);
    printf("Renamed: %s -> %s\n", old_name, new_name);
    return 0;
}

static const char* mv_aliases[] = { "rename", NULL };

const CommandDescriptor cmd_mv_desc = {
    .name = "mv",
    .aliases = mv_aliases,
    .min_prefix_len = 2,
    .description = "Rename a file or directory",
    .usage = "mv <old_name> <new_name> or rename <old_name> <new_name>",
    .help_text = "Renames a file or directory.\n  Example: mv old.txt new.txt",
    .execute = cmd_mv
};

