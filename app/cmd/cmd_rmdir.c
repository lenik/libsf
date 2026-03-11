#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_rmdir(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: rmdir <path> or rd <path> [path2] ...\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    int error_count = 0;
    // Process each path (argv[0] is command name, start from argv[1])
    for (int i = 1; i < argc; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        
        // Check if it's a directory
        uint32_t attr = sfx_getAttrEx(config, full_path);
        if (attr == FILE_ATTR_INVALID) {
            logerror_fmt("Directory does not exist: %s", argv[i]);
            error_count++;
            continue;
        }
        
        if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
            logerror_fmt("Not a directory: %s", argv[i]);
            error_count++;
            continue;
        }
        
        loglog_fmt("Removing directory: %s", full_path);
        int result = sfx_removeDir(config, full_path);
        
        if (result != 0) {
            logerror_fmt("Failed to remove directory: %s (error code: %d, %s)", 
                argv[i], result, getErrorName(result));
            error_count++;
        } else {
            loginfo_fmt("Removed directory: %s", argv[i]);
            printf("Removed directory: %s\n", argv[i]);
        }
    }
    return (error_count > 0) ? -1 : 0;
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

