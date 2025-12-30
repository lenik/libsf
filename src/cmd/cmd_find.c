#include "sf-cmd.h"
#include "string_list.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fnmatch.h>

// Find options
typedef struct {
    const char* name_pattern;
    const char* type_filter;  // "f" for file, "d" for directory
    int maxdepth;
    int mindepth;
    int print;  // Always print (default)
} find_options;

// Recursive find function
static void find_recursive(const char* path, const find_options* opts, int current_depth) {
    if (check_sigint()) {
        return;
    }
    
    // Check mindepth
    if (opts->mindepth > 0 && current_depth < opts->mindepth) {
        // Don't print, but continue searching
    } else if (opts->maxdepth >= 0 && current_depth > opts->maxdepth) {
        // Exceeded maxdepth, stop searching
        return;
    }
    
    // Get file list
    int error = 0;
    string_list* list = sfx_readDir(path, &error);
    if (!list || error != 0) {
        return;
    }
    
    // Process each entry
    for (size_t i = 0; i < list->count; i++) {
        if (check_sigint()) {
            string_list_free(list);
            return;
        }
        
        const char* item = list->items[i];
        if (!item) continue;
        
        int is_dir = 0;
        const char* name_start = NULL;
        
        // Parse the item
        if (strncmp(item, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            is_dir = 1;
            name_start = item + DIR_PREFIX_LEN;
        } else if (strncmp(item, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            is_dir = 0;
            name_start = item + FILE_PREFIX_LEN;
        } else {
            continue;
        }
        
        if (!name_start) continue;
        
        // Build full path
        char full_path[MAX_PATH];
        if (strcmp(path, "/") == 0) {
            snprintf(full_path, sizeof(full_path), "/%s", name_start);
        } else {
            snprintf(full_path, sizeof(full_path), "%s/%s", path, name_start);
        }
        
        // Check type filter
        if (opts->type_filter) {
            if (strcmp(opts->type_filter, "f") == 0 && is_dir) {
                // Skip directories when looking for files
                if (opts->maxdepth < 0 || current_depth < opts->maxdepth) {
                    find_recursive(full_path, opts, current_depth + 1);
                }
                continue;
            }
            if (strcmp(opts->type_filter, "d") == 0 && !is_dir) {
                // Skip files when looking for directories
                continue;
            }
        }
        
        // Check name pattern
        int name_matches = 1;
        if (opts->name_pattern) {
            name_matches = (fnmatch(opts->name_pattern, name_start, 0) == 0);
        }
        
        // Print if matches and depth is correct
        if (name_matches && opts->mindepth <= current_depth && 
            (opts->maxdepth < 0 || current_depth <= opts->maxdepth)) {
            printf("%s\n", full_path);
        }
        
        // Recurse into directories
        if (is_dir && (opts->maxdepth < 0 || current_depth < opts->maxdepth)) {
            find_recursive(full_path, opts, current_depth + 1);
        }
    }
    
    string_list_free(list);
}

int cmd_find(int argc, char** argv) {
    find_options opts = {0};
    opts.maxdepth = -1;  // No limit by default
    opts.mindepth = 0;
    opts.print = 1;
    
    const char* search_path = NULL;  // NULL means use current directory
    
    // Parse arguments manually (not using getopt for multi-character options)
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-name") == 0 && i + 1 < argc) {
            opts.name_pattern = argv[++i];
        } else if (strcmp(argv[i], "-type") == 0 && i + 1 < argc) {
            opts.type_filter = argv[++i];
            if (strcmp(opts.type_filter, "f") != 0 && strcmp(opts.type_filter, "d") != 0) {
                logerror_fmt("find: -type must be 'f' (file) or 'd' (directory)");
                return -1;
            }
        } else if (strcmp(argv[i], "-maxdepth") == 0 && i + 1 < argc) {
            opts.maxdepth = atoi(argv[++i]);
            if (opts.maxdepth < 0) {
                logerror_fmt("find: -maxdepth must be >= 0");
                return -1;
            }
        } else if (strcmp(argv[i], "-mindepth") == 0 && i + 1 < argc) {
            opts.mindepth = atoi(argv[++i]);
            if (opts.mindepth < 0) {
                logerror_fmt("find: -mindepth must be >= 0");
                return -1;
            }
        } else if (strcmp(argv[i], "-print") == 0) {
            opts.print = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: find [path] [options]\n");
            printf("Search for files and directories.\n\n");
            printf("Options:\n");
            printf("  -name pattern    Match files/dirs by name (supports wildcards)\n");
            printf("  -type f|d        Match files (f) or directories (d)\n");
            printf("  -maxdepth n      Maximum depth to search\n");
            printf("  -mindepth n      Minimum depth to search\n");
            printf("  -print           Print results (default)\n");
            printf("  -h, --help       Display this help and exit\n");
            printf("\nIf no path is specified, current directory is used.\n");
            return 0;
        } else if (argv[i][0] != '-') {
            // This is the search path
            search_path = argv[i];
        } else {
            logerror_fmt("find: unknown option: %s", argv[i]);
            return -1;
        }
    }
    
    // Use current directory if no path specified
    if (search_path == NULL) {
        search_path = ".";
    }
    
    // Build full path from search_path
    char full_search_path[MAX_PATH];
    if (search_path[0] == '/') {
        strncpy(full_search_path, search_path, sizeof(full_search_path) - 1);
        full_search_path[sizeof(full_search_path) - 1] = '\0';
    } else {
        build_full_path(full_search_path, sizeof(full_search_path), search_path);
    }
    
    // Normalize path (remove trailing slash)
    size_t len = strlen(full_search_path);
    while (len > 1 && full_search_path[len - 1] == '/') {
        full_search_path[len - 1] = '\0';
        len--;
    }
    
    // Check if search path exists
    uint32_t attr = sfx_getAttrEx(full_search_path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("find: %s: No such file or directory", search_path);
        return -1;
    }
    
    // Start recursive search
    int start_depth = 0;
    if (strcmp(full_search_path, "/") != 0) {
        // Count depth of starting path
        start_depth = 1;
        for (const char* p = full_search_path + 1; *p; p++) {
            if (*p == '/') start_depth++;
        }
    }
    
    // Print starting path if it matches criteria
    if (opts.mindepth <= start_depth && (opts.maxdepth < 0 || start_depth <= opts.maxdepth)) {
        int matches = 1;
        if (opts.type_filter) {
            int is_dir = ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR);
            if (strcmp(opts.type_filter, "f") == 0 && is_dir) matches = 0;
            if (strcmp(opts.type_filter, "d") == 0 && !is_dir) matches = 0;
        }
        if (opts.name_pattern) {
            const char* basename = strrchr(full_search_path, '/');
            if (basename) basename++;
            else basename = full_search_path;
            matches = (fnmatch(opts.name_pattern, basename, 0) == 0);
        }
        if (matches) {
            printf("%s\n", full_search_path);
        }
    }
    
    // Only recurse if it's a directory
    if ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
        find_recursive(full_search_path, &opts, start_depth);
    }
    
    return 0;
}

const CommandDescriptor cmd_find_desc = {
    .name = "find",
    .aliases = NULL,
    .min_prefix_len = 2,
    .description = "Search for files and directories",
    .usage = "find [path] [-name pattern] [-type f|d] [-maxdepth n] [-mindepth n]",
    .help_text = "Searches for files and directories matching the specified criteria.\n"
                 "  path          - Starting directory (default: current directory)\n"
                 "  -name pattern - Match files/dirs by name (supports wildcards)\n"
                 "  -type f|d     - Match files (f) or directories (d)\n"
                 "  -maxdepth n   - Maximum depth to search (-1 for unlimited)\n"
                 "  -mindepth n   - Minimum depth to search\n"
                 "  Examples:\n"
                 "    find . -name '*.txt'\n"
                 "    find / -type d -maxdepth 2\n"
                 "    find . -name 'test*' -type f",
    .execute = cmd_find
};

