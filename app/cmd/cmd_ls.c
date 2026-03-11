#include "../sf-cmd.h"
#include "sf-api.h"
#include <bas/base/string_list.h>
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>

// Options structure for listing
typedef struct {
    int long_format;
    int recursive;
    int show_all;
    int test_mode;
    int reverse;
    int sort_time;
    int one_per_line;
} list_options;

// Function to print file attributes in long format
static void print_file_info(const char* full_path, const char* filename, int is_dir, int long_format) {
    drive_config *config = require_config();
    if (long_format) {
        (void)sfx_getAttrEx(config, full_path); // Check file exists but don't use attributes
        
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
        
        // Print size (get actual size for files)
        if (is_dir) {
            printf("   0 ");
        } else {
            int64_t size = sfx_getSize(config, full_path);
            if (size < 0) {
                size = 0;  // Handle error case
            }
            printf("%8lld ", (long long)size);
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

// Function to dump buffer in hex
static void dump_buffer_hex(const char* buffer, size_t size) {
    printf("Buffer dump (size: %lu):\n", (unsigned long)size);
    for (size_t i = 0; i < size; i += 16) {
        printf("%08lx: ", (unsigned long)i);
        // Print hex bytes
        for (size_t j = 0; j < 16 && (i + j) < size; j++) {
            printf("%02x ", (unsigned char)buffer[i + j]);
        }
        // Pad if needed
        for (size_t j = (i + 16 < size ? 16 : size - i); j < 16; j++) {
            printf("   ");
        }
        printf(" |");
        // Print ASCII representation
        for (size_t j = 0; j < 16 && (i + j) < size; j++) {
            char c = buffer[i + j];
            printf("%c", (c >= 32 && c < 127) ? c : '.');
        }
        printf("|\n");
    }
}

// Function to list directory contents
static void list_directory(const char* path, const list_options* opts, int depth) {
    drive_config *config = require_config();
    
    // In test mode: test the raw buffer from sfx_getFileList
    if (opts->test_mode) {
        (void)path;  // Suppress unused variable warning
        char buf[4096];
        
        // Fill buffer with random bytes first
        srand((unsigned int)time(NULL));
        for (size_t i = 0; i < sizeof(buf) - 1; i++) {
            buf[i] = (char)(rand() % 256);
        }
        buf[sizeof(buf) - 1] = '\0';
        
        // Make a copy
        char* buffer_copy = malloc(sizeof(buf));
        if (buffer_copy) {
            memcpy(buffer_copy, buf, sizeof(buf));
            
            // Now get the actual file list (this will overwrite our random bytes)
            int32_t cc = sfx_getFileList(config, path, buf, sizeof(buf));
            
            if (cc > 0 && cc < (int)sizeof(buf)) {
                if (memcmp(buf, buffer_copy, sizeof(buf)) != 0) {
                    printf("\n[TEST MODE] Buffer was modified! Original vs Current:\n");
                    printf("Original buffer:\n");
                    dump_buffer_hex(buffer_copy, sizeof(buf));
                    printf("\nCurrent buffer:\n");
                    dump_buffer_hex(buf, sizeof(buf));
                } else {
                    printf("\n[TEST MODE] Buffer unchanged.\n");
                }
            }
            free(buffer_copy);
        }
    }
    
    // Get the file list
    int error = 0;
    fileent_list *list = sfx_readDir(config, path, &error);
    
    // Error code 600 means directory is empty, not an error
    if (error == 600) {
        // Empty directory, just return
        if (list) fileent_list_free(list);
        return;
    }
    
    if (list == NULL || error != 0) {
        logerror_fmt("Failed to get file list (error code: %d, %s)", 
            error, getErrorName(error));
        return;
    }
    
    // Process each item in the list
    for (size_t i = 0; i < list->count; i++) {
        if (check_sigint()) {
            fileent_list_free(list);
            return;
        }
        
        const fileent* ent = fileent_list_get(list, i);
        if (!ent || !ent->name) continue;
        
        int item_is_dir = ent->is_dir;
        const char* name = ent->name;
        
        // Build full path for the item
        char item_path[MAX_PATH];
        if (strcmp(path, "/") == 0) {
            snprintf(item_path, sizeof(item_path), "/%s", name);
        } else {
            // Normalize path - remove trailing / if present, then add /name
            size_t path_len = strlen(path);
            while (path_len > 1 && path[path_len - 1] == '/') {
                path_len--;
            }
            snprintf(item_path, sizeof(item_path), "%.*s/%s", (int)path_len, path, name);
        }
        
        // Print indentation for recursive listing
        if (opts->recursive && depth > 0) {
            for (int j = 0; j < depth; j++) {
                printf("  ");
            }
        }
        
        // Print the file info
        print_file_info(item_path, name, item_is_dir, opts->long_format);
        
        // Recursively list subdirectories if -r is specified
        if (opts->recursive && item_is_dir) {
            char subpath[MAX_PATH];
            // Build path relative to current listing path
            if (strcmp(path, "/") == 0) {
                snprintf(subpath, sizeof(subpath), "/%s", name);
            } else {
                // Normalize path - remove trailing / if present, then add /name
                size_t path_len = strlen(path);
                while (path_len > 1 && path[path_len - 1] == '/') {
                    path_len--;
                }
                snprintf(subpath, sizeof(subpath), "%.*s/%s", (int)path_len, path, name);
            }
            // Ensure subpath ends with /
            if (subpath[strlen(subpath) - 1] != '/') {
                strncat(subpath, "/", sizeof(subpath) - strlen(subpath) - 1);
            }
            list_directory(subpath, opts, depth + 1);
        }
    }
    
    fileent_list_free(list);
}

// Function to list a single file
static void list_file(const char* path, int long_format, int show_all, int test_mode) {
    drive_config *config = require_config();
    
    (void)show_all;  // Not used for single files
    uint32_t attr = sfx_getAttrEx(config, path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("ls: cannot access '%s': No such file or directory", path);
        return;
    }
    
    int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
    if (is_dir) {
        // Shouldn't happen, but handle it
        list_options opts = {.long_format = long_format, .recursive = 0, .show_all = show_all, .test_mode = test_mode};
        list_directory(path, &opts, 0);
        return;
    }
    
    // Extract filename from path
    const char* filename = strrchr(path, '/');
    if (filename) {
        filename++; // Skip the '/'
    } else {
        filename = path;
    }
    
    print_file_info(path, filename, 0, long_format);
}

int cmd_ls(int argc, char** argv) {
    int long_format = 0;
    int recursive = 0;
    int show_all = 0;  // -a flag
    int test_mode = 0;  // --test flag
    int reverse = 0;    // -r flag
    int sort_time = 0;  // -t flag
    int one_per_line = 0; // -1 flag
    char paths[16][MAX_PATH];
    int path_count = 0;
    
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"long", no_argument, 0, 'l'},
        {"recursive", no_argument, 0, 'R'},
        {"reverse", no_argument, 0, 'r'},
        {"time", no_argument, 0, 't'},
        {"test", no_argument, 0, 1000},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    // Only parse options if there are arguments (argc > 1, since argv[0] is command name)
    // opt_parse_long stops at the first non-option argument (one that doesn't start with '-')
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "alRrt1h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'l':
                long_format = 1;
                break;
            case 'R':
                recursive = 1;
                break;
            case 'r':
                reverse = 1;
                break;
            case 't':
                sort_time = 1;
                break;
            case '1':
                one_per_line = 1;
                break;
            case 1000:  // --test
                test_mode = 1;
                break;
            case 'h':
                show_help_flag = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: ls [OPTION]... [FILE]...\n");
        printf("List directory contents.\n\n");
        printf("Options:\n");
        printf("  -a, --all          do not ignore entries starting with .\n");
        printf("  -l, --long         use long listing format\n");
        printf("  -R, --recursive    list subdirectories recursively\n");
        printf("  -r, --reverse      reverse order while sorting\n");
        printf("  -t                 sort by modification time\n");
        printf("  -1                 list one file per line\n");
        printf("  --test             test mode (debug file list buffer)\n");
        printf("  -h, --help         display this help and exit\n");
        return 0;
    }
    
    // Collect remaining arguments as paths
    for (int i = parser.optind; i < argc; i++) {
        if (path_count < 16) {
            strncpy(paths[path_count], argv[i], sizeof(paths[path_count]) - 1);
            paths[path_count][sizeof(paths[path_count]) - 1] = '\0';
            path_count++;
        }
    }
    
    drive_config *config = require_config();
    
    // If no paths specified, use current directory
    if (path_count == 0) {
        const char* current_path = get_workdir();
        strncpy(paths[0], current_path, sizeof(paths[0]) - 1);
        paths[0][sizeof(paths[0]) - 1] = '\0';
        path_count = 1;
    }
    
    // Process each path
    for (int i = 0; i < path_count; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), paths[i]);
        
        // Check if it's a file or directory
        uint32_t attr = sfx_getAttrEx(config, full_path);
        if (attr == FILE_ATTR_INVALID) {
            logerror_fmt("ls: cannot access '%s': No such file or directory", paths[i]);
            continue;
        }
        
        int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
        
        if (is_dir) {
            // List directory
            if (path_count > 1) {
                // Print directory name when listing multiple paths
                printf("%s:\n", paths[i]);
            }
            list_options opts = {.long_format = long_format, .recursive = recursive, .show_all = show_all, .test_mode = test_mode, .reverse = reverse, .sort_time = sort_time, .one_per_line = one_per_line};
            list_directory(full_path, &opts, 0);
            if (path_count > 1 && i < path_count - 1) {
                printf("\n");
            }
        } else {
            // List single file
            list_file(full_path, long_format, show_all, test_mode);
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
    .usage = "ls [-alr] [--test] [path...]",
    .help_text = "Lists files and directories.\n"
                 "  -a       Show all files (currently all files are shown by default)\n"
                 "  -l       Long format (default: short format)\n"
                 "  -r       Recursive listing\n"
                 "  --test   Test mode: check if file list buffer is modified\n"
                 "  Flags can be combined (e.g., -al, -alr, -la)\n"
                 "  path     File or directory to list (default: current directory)\n"
                 "           Multiple paths can be specified",
    .execute = cmd_ls
};

