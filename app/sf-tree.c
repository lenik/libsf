#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>   // For verbose logging
#include <getopt.h>

#include "sf-base.h"
#include "sf-api.h"
#include <bas/log/uselog.h>

#define BUFFER_SIZE 4096
#define COLOR_DIR   "\033[1;34m"
#define COLOR_RESET "\033[0m"
#define MAX_DEPTH 100

// Global variables for options (keeping only the ones specific to this tool)
static int show_hidden = 0;
static int max_depth = -1;  // -1 means no limit

// Global config variable
static drive_config *config = NULL;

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
    
    // Initialize config first (before parsing options)
    config = sfx_init();
    if (!config) {
        fprintf(stderr, "Failed to initialize drive configuration\n");
        exit(EXIT_FAILURE);
    }
    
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
                drive_config_drive(config, optarg);
                break;
            case 'p':
                drive_config_partition(config, atoi(optarg));
                break;
            case 'P':
                drive_config_password(config, optarg);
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
                free(config);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                free(config);
                exit(EXIT_FAILURE);
        }
    }
    
    // Handle non-option arguments (path)
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
    
    // Connect to drive
    if (!sfx_start(config)) {
        free(config);
        exit(EXIT_FAILURE);
    }
    
    // Print root
    printf("%s\n", path);
    
    // List directory tree
    tree_directory(path, "", 0, 1);
    
    // Disconnect
    sfx_stop(config);
    free(config);
    
    return 0;
}

static int tree_directory(const char* path, const char* prefix, int depth, int is_last) {
    if (max_depth >= 0 && depth >= max_depth) {
        return 0;
    }
    
    int error = 0;
    fileent_list* list = sfx_readDir(config, path, &error);
    
    if (list == NULL) {
        fprintf(stderr, "Failed to get file list for %s (error code: %d, %s)\n", 
                path, error, getErrorName(error));
        return -1;
    }
    
    // Parse the file list
    char** entries = malloc(sizeof(char*) * list->count);
    int* is_dir = malloc(sizeof(int) * list->count);
    int entry_count = 0;
    
    if (!entries || !is_dir) {
        fprintf(stderr, "Memory allocation failed\n");
        if (entries) free(entries);
        if (is_dir) free(is_dir);
        fileent_list_free(list);
        return -1;
    }
    
    // Process each item in the list
    for (size_t i = 0; i < list->count && entry_count < 1000; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (!ent || !ent->name) continue;
        
        const char* name_start = ent->name;
        int dir_flag = ent->is_dir ? 1 : 0;
        
        size_t name_len = strlen(name_start);
        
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
    }
    
    // Print entries
    for (int i = 0; i < entry_count; i++) {
        // Print prefix
        printf("%s", prefix);
        
        // Print branch characters, highlight dirs with ANSI, append '/' to dirs
        if (i == entry_count - 1) {
            if (is_dir[i])
                printf("└── %s%s/%s\n", COLOR_DIR, entries[i], COLOR_RESET);
            else
                printf("└── %s\n", entries[i]);
        } else {
            if (is_dir[i])
                printf("├── %s%s/%s\n", COLOR_DIR, entries[i], COLOR_RESET);
            else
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
    fileent_list_free(list);
    
    return 0;
}