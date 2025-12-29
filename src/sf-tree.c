#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>   // For verbose logging
#include <getopt.h>

#include "sf-base.h"
#include "logging.h"

#define BUFFER_SIZE 4096
#define MAX_DEPTH 100

// Global variables for options (keeping only the ones specific to this tool)
static int show_hidden = 0;
static int max_depth = -1;  // -1 means no limit

// Function prototypes
static void print_usage(const char* program_name);
static int tree_directory(const char* path, const char* prefix, int depth, int is_last);

static void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path]\n", program_name);
    printf("List directories in tree format on SF storage device\n\n");
    printf("Options:\n");
    printf("  -a, --all            Show hidden files\n");
    printf("  -d, --drive <drive>  Specify drive (default: first available)\n");
    printf("  -p, --partition <n>  Specify partition number (default: 0)\n");
    printf("  -P, --password <pwd> Specify password\n");
    printf("  -L, --max-depth <n>  Max display depth of the tree\n");
    printf("  -v, --verbose        Increase verbosity\n");
    printf("  -q, --quiet          Decrease verbosity\n");
    printf("  -h, --help           Show this help message\n");
    printf("\nIf no path is specified, \"/\" is used as default.\n");
}

int main(int argc, char *argv[]) {
    char path[256] = "/";
    int opt;
    int option_index = 0;
    
    // Command line options
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"drive", required_argument, 0, 'd'},
        {"partition", required_argument, 0, 'p'},
        {"password", required_argument, 0, 'P'},
        {"max-depth", required_argument, 0, 'L'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "ad:p:P:L:vqh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'a':
                show_hidden = 1;
                break;
            case 'd':
                sfx_setDrive(optarg);
                break;
            case 'p':
                sfx_setPartition(atoi(optarg));
                break;
            case 'P':
                sfx_setPassword(optarg);
                break;
            case 'L':
                max_depth = atoi(optarg);
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                print_usage(argv[0]);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
        }
    }
    
    // Handle non-option arguments (path)
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
    
    // Connect to drive
    if (!SFStart()) {
        exit(EXIT_FAILURE);
    }
    
    // Print root
    printf("%s\n", path);
    
    // List directory tree
    tree_directory(path, "", 0, 1);
    
    // Disconnect
    SFStop();
    
    return 0;
}

static int tree_directory(const char* path, const char* prefix, int depth, int is_last) {
    if (max_depth >= 0 && depth >= max_depth) {
        return 0;
    }
    
    int error = 0, count = 0;
    char *file_list = sfx_getFileList(path, &count, &error);
    
    if (file_list == NULL) {
        fprintf(stderr, "Failed to get file list for %s (error code: %d, %s)\n", 
                path, error, getErrorName(error));
        return -1;
    }
    
    // Parse the file list
    char* current_pos = file_list;
    char** entries = malloc(sizeof(char*) * count);
    int* is_dir = malloc(sizeof(int) * count);
    int entry_count = 0;
    
    if (!entries || !is_dir) {
        fprintf(stderr, "Memory allocation failed\n");
        if (entries) free(entries);
        if (is_dir) free(is_dir);
        free(file_list);
        return -1;
    }
    
    // Process each item in the list
    while (current_pos && *current_pos && entry_count < 1000) {
        char* name_start = NULL;
        int name_len = 0;
        int dir_flag = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory - skip the header and the separator
            name_start = current_pos + DIR_PREFIX_LEN;
            dir_flag = 1;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            // File - skip the header and the separator
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                // Move to next item
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                name_len = strlen(name_start);
                // End of list
                current_pos = NULL;
            }
            
            // Check for hidden files if not showing all
            if (show_hidden || (name_len > 0 && name_start[0] != '.')) {
                entries[entry_count] = malloc(name_len + 1);
                if (entries[entry_count]) {
                    strncpy(entries[entry_count], name_start, name_len);
                    entries[entry_count][name_len] = '\0';
                    is_dir[entry_count] = dir_flag;
                    entry_count++;
                }
            }
        } else {
            // Skip to next item separator or end
            char* item_end = strstr(current_pos, ITEM_SEPARATOR);
            if (item_end) {
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
    }
    
    // Print entries
    for (int i = 0; i < entry_count; i++) {
        // Print prefix
        printf("%s", prefix);
        
        // Print branch characters
        if (i == entry_count - 1) {
            printf("└── %s\n", entries[i]);
        } else {
            printf("├── %s\n", entries[i]);
        }
        
        // Recursively print subdirectories
        if (is_dir[i]) {
            char new_prefix[256];
            char sub_path[512];
            
            if (strcmp(path, "/") == 0) {
                snprintf(sub_path, sizeof(sub_path), "/%s", entries[i]);
            } else {
                snprintf(sub_path, sizeof(sub_path), "%s/%s", path, entries[i]);
            }
            
            if (i == entry_count - 1) {
                snprintf(new_prefix, sizeof(new_prefix), "%s    ", prefix);
            } else {
                snprintf(new_prefix, sizeof(new_prefix), "%s│   ", prefix);
            }
            
            tree_directory(sub_path, new_prefix, depth + 1, i == entry_count - 1);
        }
        
        free(entries[i]);
    }
    
    free(entries);
    free(is_dir);
    free(file_list);
    
    return 0;
}