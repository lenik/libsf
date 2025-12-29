#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_rm(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: rm <path> or delete <path>\n");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), args);
    
    // Check if it's a file
    uint32_t attr = sfx_getAttrEx(full_path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("File does not exist: %s", args);
        return -1;
    }
    
    if ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
        logerror_fmt("Is a directory: %s (use rmdir instead)", args);
        return -1;
    }
    
    loglog_fmt("Removing file: %s", full_path);
    int result = sfx_delete(full_path);
    
    if (result != 0) {
        logerror_fmt("Failed to remove file: %s (error code: %d, %s)", 
            args, result, getErrorName(result));
        return -1;
    }
    loginfo_fmt("Removed file: %s", args);
    printf("Removed file: %s\n", args);
    return 0;
}

static const char* rm_aliases[] = { "delete", NULL };

const CommandDescriptor cmd_rm_desc = {
    .name = "rm",
    .aliases = rm_aliases,
    .min_prefix_len = 2,
    .description = "Remove file",
    .usage = "rm <path> or delete <path>",
    .help_text = "Removes a file.\n  Example: rm file.txt or delete /home/oldfile",
    .execute = cmd_rm
};

