#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <getopt.h>
#include <linux/limits.h>

#include "sf-base.h"
#include "sf-api.h"
#include <bas/log/uselog.h>

#define BUFFER_SIZE 4096

// Global variables for options (keeping only the ones specific to this tool)
static int show_all = 0;  // -a option
static int long_format = 0; // -l option

// Global config variable
static drive_config *config = NULL;

// Function prototypes
static void print_usage(const char* program_name);
static void print_file_long(const char *dir, const char* filename, int is_dir);
static void print_file_list(const char *dir, char* file_list, int count);
static int list_directory(const char* path);

static void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path]\n", program_name);
    printf("List directory contents on SF storage device\n\n");
    printf("Options:\n");
    printf("  -a, --all            Do not ignore entries starting with .\n");
    printf("  -l, --long           Use a long listing format\n");
    printf("  -d, --drive <drive>  Specify drive (default: first available)\n");
    printf("  -p, --partition <n>  Specify partition number (default: 0)\n");
    printf("  -P, --password <pwd> Specify password\n");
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
        {"long", no_argument, 0, 'l'},
        {"drive", required_argument, 0, 'd'},
        {"partition", required_argument, 0, 'p'},
        {"password", required_argument, 0, 'P'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "ald:p:P:vqh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'l':
                long_format = 1;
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
    
    // List directory
    int result = list_directory(path);
    
    // Disconnect
    sfx_stop(config);
    free(config);
    
    return result;
}

static int list_directory(const char* path) {
    int error = 0;
    fileent_list *list = sfx_readDir(config, path, &error);
    
    // Error code 600 means directory is empty, not an error
    if (error == 600) {
        // Empty directory - just return successfully (no files to list)
        if (list) fileent_list_free(list);
        return 0;
    }
    
    if (list == NULL) {
        fprintf(stderr, "Failed to get file list for %s (error code: %d, %s)\n", 
                path, error, getErrorName(error));
        return -1;
    }
    
    if (error != 0) {
        fprintf(stderr, "Error getting file list for %s (error code: %d, %s)\n", 
                path, error, getErrorName(error));
    }
    
    // Convert fileent_list to old format for print_file_list
    // Build a temporary string in the old format
    size_t total_len = 0;
    for (size_t i = 0; i < list->count; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (ent && ent->name) {
            total_len += strlen(ent->name);
            total_len += ent->is_dir ? config->dir_prefix_len : config->file_prefix_len;
            if (i < list->count - 1) {
                total_len += config->item_separator_len;
            }
        }
    }
    
    char *file_list = malloc(total_len + 1);
    if (file_list) {
        file_list[0] = '\0';
        for (size_t i = 0; i < list->count; i++) {
            const fileent* ent = fileent_list_get(list, i);
            if (ent && ent->name) {
                // Add prefix based on is_dir
                if (ent->is_dir) {
                    strcat(file_list, config->dir_prefix);
                } else {
                    strcat(file_list, config->file_prefix);
                }
                strcat(file_list, ent->name);
                if (i < list->count - 1) {
                    strcat(file_list, config->item_separator);
                }
            }
        }
        print_file_list(path, file_list, (int)list->count);
        free(file_list);
    }
    
    fileent_list_free(list);
    return 0;
}

// Function to print file attributes in long format
static void print_file_long(const char *dir, const char* filename, int is_dir) {
    // Print file type
    if (is_dir) {
        printf("d");
    } else {
        printf("-");
    }
    
    // Print permissions (using default values since we can't get real permissions)
    printf("rwxr-xr-x");
    
    // Print owner, group (using default values)
    printf(" 1 user group");
    
    // Print size (using 0 for directories, would need actual size for files)
    long size = 0;
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", dir, filename);

    if (! is_dir) {
        size = sfx_getSize(config, path);
    }

    printf(" %8ld", size);
    
    // Print date (using current date as placeholder)
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char date_str[20];
    strftime(date_str, sizeof(date_str), "%b %d %H:%M", tm_info);
    printf(" %s", date_str);
    
    // Print filename
    printf(" %s\n", filename);
}

// Function to print file list in normal format
static void print_file_list(const char *dir, char* file_list, int count) {
    char* current_pos = file_list;
    char name[256];
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        char* name_start = NULL;
        int name_len = 0;
        bool is_dir = false;
        
        // Parse the item
        if (strncmp(current_pos, config->dir_prefix, config->dir_prefix_len) == 0) {
            // Directory - skip the header and the separator
            name_start = current_pos + config->dir_prefix_len;
            is_dir = true;
        } else if (strncmp(current_pos, config->file_prefix, config->file_prefix_len) == 0) {
            // File - skip the header and the separator
            name_start = current_pos + config->file_prefix_len;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, config->item_separator);
            if (item_end) {
                name_len = item_end - name_start;
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Check for hidden files if not showing all
                if (show_all || name[0] != '.') {
                    if (long_format) {
                        print_file_long(dir, name, is_dir);
                    } else {
                        printf("%s\n", name);
                    }
                }
                
                // Move to next item
                current_pos = item_end + config->item_separator_len;
            } else {
                name_len = strlen(name_start);
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Check for hidden files if not showing all
                if (show_all || name[0] != '.') {
                    if (long_format) {
                        print_file_long(dir, name, is_dir);
                    } else {
                        printf("%s\n", name);
                    }
                }
                
                // End of list
                break;
            }
        } else {
            // Skip to next item separator or end
            char* item_end = strstr(current_pos, config->item_separator);
            if (item_end) {
                current_pos = item_end + config->item_separator_len;
            } else {
                break;
            }
        }
    }
}