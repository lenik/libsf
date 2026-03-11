#include "../sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_cd(int argc, char** argv) {
    drive_config *config = require_config();

    // argv[0] is command name, argv[1] is the path argument
    const char* path = (argc > 1 && argv[1]) ? argv[1] : "/";

    // Get current working directory
    const char* current_path = get_workdir();

    // Handle special cases: "cd ." and "cd .."
    if (strcmp(path, ".") == 0) {
        // cd . is a no-op - stay in current directory
        printf("Current path: %s\n", current_path);
        return 0;
    }

    if (strcmp(path, "..") == 0) {
        // cd .. - go to parent directory
        if (strcmp(current_path, "/") == 0) {
            // Already at root, stay here
            printf("Current path: /\n");
            return 0;
        }

        // Find last slash and construct new path
        char new_path[MAX_PATH];
        strcpy(new_path, current_path);
        char* last_slash = strrchr(new_path, '/');
        if (last_slash != NULL) {
            if (last_slash == new_path) {
                // Only one slash, go to root
                new_path[1] = '\0';
            } else {
                // Remove last component
                *last_slash = '\0';
            }
        }

        // Save to drive-specific CWD
        set_workdir(new_path);

        printf("Current path: %s\n", new_path);
        return 0;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), path);

    // Check if it's a directory
    uint32_t attr = sfx_getAttrEx(config, full_path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("Directory does not exist: %s", path);
        return -1;
    }
    if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        logerror_fmt("Not a directory: %s", path);
        return -1;
    }

    // Update current path
    char new_path[MAX_PATH];
    if (path[0] == '/') {
        strncpy(new_path, path, sizeof(new_path) - 1);
    } else {
        // Relative path - handle .. in path
        if (strncmp(path, "../", 3) == 0 || strcmp(path, "..") == 0) {
            // Handle .. in relative path
            strcpy(new_path, current_path);
            if (strcmp(new_path, "/") != 0) {
                char* last_slash = strrchr(new_path, '/');
                if (last_slash != NULL) {
                    if (last_slash == new_path) {
                        new_path[1] = '\0';
                    } else {
                        *last_slash = '\0';
                    }
                }
            }
            // Continue with remaining path after ..
            if (strlen(path) > 2 && path[2] == '/') {
                const char* remaining_path = path + 3;
                if (strlen(remaining_path) > 0) {
                    // Normalize new_path to remove trailing slash
                    char normalized_current[MAX_PATH];
                    strcpy(normalized_current, new_path);
                    // Remove trailing slash if present
                    size_t len = strlen(normalized_current);
                    while (len > 1 && normalized_current[len - 1] == '/') {
                        normalized_current[len - 1] = '\0';
                        len--;
                    }
                    char temp_path[1024];
                    snprintf(temp_path, sizeof(temp_path), "%s/%s", normalized_current, remaining_path);
                    strcpy(new_path, temp_path);
                }
            }
        } else {
            // Normal relative path
            if (strcmp(current_path, "/") != 0) {
                // Normalize current_path to remove trailing slash
                char normalized_current[MAX_PATH];
                strcpy(normalized_current, current_path);
                // Remove trailing slash if present
                size_t len = strlen(normalized_current);
                while (len > 1 && normalized_current[len - 1] == '/') {
                    normalized_current[len - 1] = '\0';
                    len--;
                }
                char temp_path[1024];
                snprintf(temp_path, sizeof(temp_path), "%s/%s", normalized_current, path);
                strcpy(new_path, temp_path);
            } else {
                snprintf(new_path, sizeof(new_path), "/%s", path);
            }
        }
    }
    new_path[sizeof(new_path) - 1] = '\0';

    // Normalize path (remove trailing slash except for root)
    size_t len = strlen(new_path);
    while (len > 1 && new_path[len - 1] == '/') {
        new_path[len - 1] = '\0';
        len--;
    }

    // Save to drive-specific CWD
    set_workdir(new_path);

    printf("Current path: %s\n", new_path);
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

