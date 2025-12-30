#include "sf-cmd.h"
#include "string_list.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Recursively calculate size of a directory or file
static int64_t calculate_size(const char* path, int depth, int* error, int print_entries, int max_depth, int human_readable) {
    int64_t total_size = 0;
    int local_error = 0;
    
    if (check_sigint()) {
        if (error) *error = -1;
        return 0;
    }
    
    // Check max depth
    if (max_depth >= 0 && depth > max_depth) {
        return 0;
    }
    
    // Get file attributes
    uint32_t attr = sfx_getAttrEx(path);
    if (attr == FILE_ATTR_INVALID) {
        if (error) *error = -1;
        return 0;
    }
    
    int is_dir = ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR);
    
    if (is_dir) {
        // For directories, recursively calculate size
        int dir_error = 0;
        string_list* list = sfx_readDir(path, &dir_error);
        
        if (list && dir_error == 0) {
            for (size_t i = 0; i < list->count; i++) {
                if (check_sigint()) {
                    string_list_free(list);
                    if (error) *error = -1;
                    return total_size;
                }
                
                const char* item = list->items[i];
                if (!item) continue;
                
                int item_is_dir = 0;
                const char* name_start = NULL;
                
                // Parse the item
                if (strncmp(item, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
                    item_is_dir = 1;
                    name_start = item + DIR_PREFIX_LEN;
                } else if (strncmp(item, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
                    item_is_dir = 0;
                    name_start = item + FILE_PREFIX_LEN;
                } else {
                    continue;
                }
                
                if (!name_start) continue;
                
                // Build full path
                char subpath[MAX_PATH];
                if (strcmp(path, "/") == 0) {
                    snprintf(subpath, sizeof(subpath), "/%s", name_start);
                } else {
                    // Normalize path
                    size_t path_len = strlen(path);
                    while (path_len > 1 && path[path_len - 1] == '/') {
                        path_len--;
                    }
                    snprintf(subpath, sizeof(subpath), "%.*s/%s", (int)path_len, path, name_start);
                }
                
                // Recursively calculate size
                int sub_error = 0;
                int64_t sub_size = calculate_size(subpath, depth + 1, &sub_error, print_entries, max_depth, human_readable);
                if (sub_error == 0) {
                    total_size += sub_size;
                }
            }
            string_list_free(list);
        }
        
        // Directory itself takes some space (typically 4096 bytes)
        total_size += 4096;
    } else {
        // For files, get the actual size
        int64_t file_size = sfx_getSize(path);
        if (file_size < 0) {
            file_size = 0;
        }
        total_size = file_size;
    }
    
    if (error) *error = local_error;
    return total_size;
}

// Format size in human readable format
static void format_size(int64_t size, char* buffer, size_t buffer_size, int human_readable) {
    if (human_readable) {
        const char* units[] = {"B", "K", "M", "G", "T", "P"};
        double value = (double)size;
        int unit_index = 0;
        
        // Convert to appropriate unit (1024-based)
        while (value >= 1024.0 && unit_index < 5) {
            value /= 1024.0;
            unit_index++;
        }
        
        // Format with appropriate precision
        if (unit_index == 0) {
            snprintf(buffer, buffer_size, "%ld%s", (long)value, units[unit_index]);
        } else if (value < 10.0) {
            snprintf(buffer, buffer_size, "%.1f%s", value, units[unit_index]);
        } else {
            snprintf(buffer, buffer_size, "%.0f%s", value, units[unit_index]);
        }
    } else {
        // Default: 1024-byte blocks
        int64_t blocks = (size + 1023) / 1024;
        snprintf(buffer, buffer_size, "%ld", (long)blocks);
    }
}

int cmd_du(int argc, char** argv) {
    int human_readable = 0;
    int summarize = 0;
    int max_depth = -1;
    int show_all = 0;
    
    const char* search_path = ".";
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--human-readable") == 0) {
            human_readable = 1;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--summarize") == 0) {
            summarize = 1;
        } else if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--all") == 0) {
            show_all = 1;
        } else if (strncmp(argv[i], "--max-depth=", 12) == 0) {
            max_depth = atoi(argv[i] + 12);
        } else if (strcmp(argv[i], "--max-depth") == 0 && i + 1 < argc) {
            max_depth = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: du [OPTION]... [FILE]...\n");
            printf("Summarize disk usage of each FILE, recursively for directories.\n\n");
            printf("Options:\n");
            printf("  -a, --all            write counts for all files, not just directories\n");
            printf("  -h, --human-readable print sizes in human readable format\n");
            printf("  -s, --summarize      display only a total for each argument\n");
            printf("      --max-depth=N    print the total for a directory only if it is N\n");
            printf("                       or fewer levels below the command line argument\n");
            printf("      --help           display this help and exit\n");
            return 0;
        } else if (argv[i][0] != '-') {
            search_path = argv[i];
        } else {
            logerror_fmt("du: unknown option: %s", argv[i]);
            return -1;
        }
    }
    
    // Build full path
    char full_path[MAX_PATH];
    if (search_path[0] == '/') {
        strncpy(full_path, search_path, sizeof(full_path) - 1);
        full_path[sizeof(full_path) - 1] = '\0';
    } else {
        build_full_path(full_path, sizeof(full_path), search_path);
    }
    
    // Normalize path
    size_t len = strlen(full_path);
    while (len > 1 && full_path[len - 1] == '/') {
        full_path[len - 1] = '\0';
        len--;
    }
    
    // Check if path exists
    uint32_t attr = sfx_getAttrEx(full_path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("du: %s: No such file or directory", search_path);
        return -1;
    }
    
    // Calculate size
    int error = 0;
    int64_t size = calculate_size(full_path, 0, &error, !summarize, max_depth, human_readable);
    
    if (error != 0) {
        logerror_fmt("du: error calculating size for %s", search_path);
        return -1;
    }
    
    // Format and print size
    char size_str[64];
    format_size(size, size_str, sizeof(size_str), human_readable);
    printf("%s\t%s\n", size_str, search_path);
    
    return 0;
}

const CommandDescriptor cmd_du_desc = {
    .name = "du",
    .aliases = NULL,
    .min_prefix_len = 2,
    .description = "Estimate file space usage",
    .usage = "du [OPTION]... [FILE]...",
    .help_text = "Summarize disk usage of each FILE, recursively for directories.\n"
                 "  -h, --human-readable  print sizes in human readable format\n"
                 "  -s, --summarize       display only a total for each argument\n"
                 "  --max-depth=N         limit depth of recursion\n"
                 "  Example: du -h /path/to/dir",
    .execute = cmd_du
};

