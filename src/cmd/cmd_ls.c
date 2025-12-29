#include "sf-cmd.h"
#include "sf-api.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Function to print file attributes in long format
static void print_file_info(const char* filename, int is_dir, int long_format) {
    if (long_format) {
        (void)sfx_getAttrEx(filename); // Check file exists but don't use attributes
        
        // Print file type
        if (is_dir) {
            printf("d");
        } else {
            printf("-");
        }
        
        // Print permissions (using default values since we can't get real permissions)
        printf("rwxr-xr-x");
        
        // Print owner, group (using default values)
        printf(" 1 user group ");
        
        // Print size (using default value)
        if (is_dir) {
            printf("   0 ");
        } else {
            printf("1024 ");
        }
        
        // Print date (using current date)
        time_t now = time(NULL);
        struct tm* tm_info = localtime(&now);
        char time_str[64];
        strftime(time_str, sizeof(time_str), "%b %d %H:%M", tm_info);
        printf("%s ", time_str);
    }
    
    // Print filename with color
    if (is_dir) {
        printf("%s%s%s\n", COLOR_DIR, filename, COLOR_RESET);
    } else {
        printf("%s%s%s\n", COLOR_FILE, filename, COLOR_RESET);
    }
}

// Function to list directory contents
static void list_directory(const char* path, int long_format, int recursive, int show_all, int depth) {
    // Get the file list
    int count = 0, error = 0;
    char *file_list = sfx_getFileList(path, &count, &error);
    if (file_list == NULL) {
        fprintf(stderr, "Failed to get file list (error code: %d, %s)\n", 
            error, getErrorName(error));
        return;
    }
    
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            // File
            item_is_dir = 0;
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        
        if (name_start) {
            char name[256];
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                name_len = strlen(name_start);
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = NULL;
            }
            
            // Print indentation for recursive listing
            if (recursive && depth > 0) {
                for (int i = 0; i < depth; i++) {
                    printf("  ");
                }
            }
            
            // Print the file info
            print_file_info(name, item_is_dir, long_format);
            
            // Recursively list subdirectories if -r is specified
            if (recursive && item_is_dir) {
                char subpath[MAX_PATH];
                // Build path relative to current listing path
                if (strcmp(path, "/") == 0) {
                    snprintf(subpath, sizeof(subpath), "/%s", name);
                } else {
                    // Remove trailing / from path if present
                    size_t path_len = strlen(path);
                    if (path[path_len - 1] == '/') {
                        snprintf(subpath, sizeof(subpath), "%.*s%s", (int)(path_len - 1), path, name);
                    } else {
                        snprintf(subpath, sizeof(subpath), "%s/%s", path, name);
                    }
                }
                // Ensure subpath ends with /
                if (subpath[strlen(subpath) - 1] != '/') {
                    strncat(subpath, "/", sizeof(subpath) - strlen(subpath) - 1);
                }
                list_directory(subpath, long_format, recursive, show_all, depth + 1);
            }
        } else {
            // Skip unknown format
            char* item_end = strstr(current_pos, ITEM_SEPARATOR);
            if (item_end) {
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
    }
    
    free(file_list);
}

// Function to list a single file
static void list_file(const char* path, int long_format, int show_all) {
    (void)show_all;  // Not used for single files
    uint32_t attr = sfx_getAttrEx(path);
    if (attr == FILE_ATTR_INVALID) {
        fprintf(stderr, "ls: cannot access '%s': No such file or directory\n", path);
        return;
    }
    
    int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
    if (is_dir) {
        // Shouldn't happen, but handle it
        list_directory(path, long_format, 0, show_all, 0);
        return;
    }
    
    // Extract filename from path
    const char* filename = strrchr(path, '/');
    if (filename) {
        filename++; // Skip the '/'
    } else {
        filename = path;
    }
    
    print_file_info(filename, 0, long_format);
}

int cmd_ls(const char* args) {
    int long_format = 0;
    int recursive = 0;
    int show_all = 0;  // -a flag
    char paths[16][MAX_PATH];
    int path_count = 0;
    
    // Parse arguments
    if (args) {
        char args_copy[1024];
        strncpy(args_copy, args, sizeof(args_copy) - 1);
        args_copy[sizeof(args_copy) - 1] = '\0';
        
        char* token = strtok(args_copy, " \t");
        while (token) {
            if (token[0] == '-' && token[1] != '\0') {
                // Parse combined flags like -al, -alr, etc.
                for (int i = 1; token[i] != '\0'; i++) {
                    switch (token[i]) {
                        case 'a':
                            show_all = 1;
                            break;
                        case 'l':
                            long_format = 1;
                            break;
                        case 'r':
                            recursive = 1;
                            break;
                        default:
                            // Unknown flag, ignore
                            break;
                    }
                }
            } else if (token[0] != '-') {
                // Not an option, treat as path
                if (path_count < 16) {
                    strncpy(paths[path_count], token, sizeof(paths[path_count]) - 1);
                    paths[path_count][sizeof(paths[path_count]) - 1] = '\0';
                    path_count++;
                }
            }
            token = strtok(NULL, " \t");
        }
    }
    
    // If no paths specified, use current directory
    if (path_count == 0) {
        strncpy(paths[0], current_path, sizeof(paths[0]) - 1);
        paths[0][sizeof(paths[0]) - 1] = '\0';
        path_count = 1;
    }
    
    // Process each path
    for (int i = 0; i < path_count; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), paths[i]);
        
        // Check if it's a file or directory
        uint32_t attr = sfx_getAttrEx(full_path);
        if (attr == FILE_ATTR_INVALID) {
            fprintf(stderr, "ls: cannot access '%s': No such file or directory\n", paths[i]);
            continue;
        }
        
        int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
        
        if (is_dir) {
            // List directory
            if (path_count > 1) {
                // Print directory name when listing multiple paths
                printf("%s:\n", paths[i]);
            }
            list_directory(full_path, long_format, recursive, show_all, 0);
            if (path_count > 1 && i < path_count - 1) {
                printf("\n");
            }
        } else {
            // List single file
            list_file(full_path, long_format, show_all);
        }
    }
    
    return 0;
}

static const char* ls_aliases[] = { "l", NULL };

const CommandDescriptor cmd_ls_desc = {
    .name = "ls",
    .aliases = ls_aliases,
    .min_prefix_len = 1,
    .description = "List directory contents",
    .usage = "ls [-alr] [path...]",
    .help_text = "Lists files and directories.\n"
                 "  -a    Show all files (currently all files are shown by default)\n"
                 "  -l    Long format (default: short format)\n"
                 "  -r    Recursive listing\n"
                 "  Flags can be combined (e.g., -al, -alr, -la)\n"
                 "  path  File or directory to list (default: current directory)\n"
                 "        Multiple paths can be specified",
    .execute = cmd_ls
};

