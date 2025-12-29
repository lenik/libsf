#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_cd(const char* args) {
    const char* path = args && strlen(args) > 0 ? args : "/";
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), path);
    
    // Check if it's a directory
    uint32_t attr = sfx_getAttrEx(full_path);
    if (attr == FILE_ATTR_INVALID) {
        fprintf(stderr, "Directory does not exist: %s\n", path);
        return -1;
    }
    if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        fprintf(stderr, "Not a directory: %s\n", path);
        return -1;
    }
    
    // Update current path
    if (path[0] == '/') {
        strncpy(current_path, path, sizeof(current_path) - 1);
    } else {
        // Relative path - simple concatenation (no .. handling for now)
        if (strcmp(current_path, "/") != 0) {
            snprintf(current_path, sizeof(current_path), "%s/%s", current_path, path);
        } else {
            snprintf(current_path, sizeof(current_path), "/%s", path);
        }
    }
    current_path[sizeof(current_path) - 1] = '\0';
    
    // Save to drive-specific CWD
    save_current_path_to_drive();
    
    printf("Current path: %s\n", current_path);
    return 0;
}

static const char* cd_aliases[] = { "chdir", "c", NULL };

const CommandDescriptor cmd_cd_desc = {
    .name = "cd",
    .aliases = cd_aliases,
    .min_prefix_len = 2,
    .description = "Change directory",
    .usage = "cd <directory>",
    .help_text = "Changes the current working directory.\n  Example: cd /home or cd subdir",
    .execute = cmd_cd
};

