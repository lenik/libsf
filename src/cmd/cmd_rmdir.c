#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_rmdir(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: rmdir <path> or rd <path>\n");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), args);
    
    // Check if it's a directory
    uint32_t attr = sfx_getAttrEx(full_path);
    if (attr == FILE_ATTR_INVALID) {
        fprintf(stderr, "Directory does not exist: %s\n", args);
        return -1;
    }
    
    if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        fprintf(stderr, "Not a directory: %s\n", args);
        return -1;
    }
    
    logmesg_fmt("Removing directory: %s\n", full_path);
    int result = sfx_removeDir(full_path);
    
    if (result != 0) {
        fprintf(stderr, "Failed to remove directory: %s (error code: %d, %s)\n", 
            args, result, getErrorName(result));
        return -1;
    }
    printf("Removed directory: %s\n", args);
    return 0;
}

static const char* rmdir_aliases[] = { "rd", NULL };

const CommandDescriptor cmd_rmdir_desc = {
    .name = "rmdir",
    .aliases = rmdir_aliases,
    .min_prefix_len = 2,
    .description = "Remove directory",
    .usage = "rmdir <path> or rd <path>",
    .help_text = "Removes a directory.\n  Example: rmdir /home/olddir or rd subdir",
    .execute = cmd_rmdir
};

