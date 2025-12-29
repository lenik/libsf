#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <stdint.h>
#include <math.h>

#include "sf-base.h"
#include "logging.h"
#include "string_list.h"

#define MAX_DEPTH 1000
#define PATH_MAX 4096

// Global variables for options
static int human_readable = 0;      // -h, --human-readable
static int summarize = 0;           // -s, --summarize
static int show_all = 0;            // -a, --all
static int max_depth = -1;          // -d, --max-depth=N (-1 means no limit)
static int show_total = 0;          // -c, --total
static int block_size = 0;         // 0=default (1024), 1=bytes, 2=KB, 3=MB

// Function prototypes
static void print_usage(const char* program_name);
static int64_t calculate_size_with_print(const char* path, int depth, int* error, int print_entries);
static void format_size(int64_t size, char* buffer, size_t buffer_size);

static void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path...]\n", program_name);
    printf("Display disk usage of files and directories on SF storage device\n\n");
    printf("Options:\n");
    printf("  -a, --all            Write counts for all files, not just directories\n");
    printf("  -b, --bytes          Print sizes in bytes\n");
    printf("  -c, --total          Produce a grand total\n");
    printf("  --max-depth=N         Print the total for a directory only if it is N\n");
    printf("                       or fewer levels below the command line argument\n");
    printf("  -h, --human-readable Print sizes in human readable format (e.g., 1K 234M 2G)\n");
    printf("  -k                    Print sizes in 1024-byte blocks (default)\n");
    printf("  -m                    Print sizes in 1MB blocks\n");
    printf("  -s, --summarize       Display only a total for each argument\n");
    printf("  --drive <drive>       Specify drive (default: first available)\n");
    printf("  -p, --partition <n>   Specify partition number (default: 0)\n");
    printf("  -P, --password <pwd>  Specify password\n");
    printf("  -v, --verbose         Increase verbosity\n");
    printf("  -q, --quiet          Decrease verbosity\n");
    printf("  --help                Show this help message\n");
    printf("\nIf no path is specified, \"/\" is used as default.\n");
}

// Format size according to block_size or human_readable option
static void format_size(int64_t size, char* buffer, size_t buffer_size) {
    if (human_readable) {
        // Human readable format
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
        // Block-based format
        int64_t display_size = size;
        
        switch (block_size) {
            case 1: // bytes
                display_size = size;
                break;
            case 2: // KB (1024-byte blocks) - default
                display_size = (size + 1023) / 1024;
                break;
            case 3: // MB
                display_size = (size + 1048575) / 1048576;
                break;
            default: // default is KB
                display_size = (size + 1023) / 1024;
                break;
        }
        
        snprintf(buffer, buffer_size, "%ld", (long)display_size);
    }
}

// Recursively calculate size of a directory or file
// If print_entries is true, also print individual entries
static int64_t calculate_size_with_print(const char* path, int depth, int* error, int print_entries) {
    int64_t total_size = 0;
    int local_error = 0;
    
    // Check max depth
    if (max_depth >= 0 && depth > max_depth) {
        return 0;
    }
    
    // First, try to get directory listing to determine if it's a directory
    string_list* list = sfx_readDir(path, &local_error);
    
    // Error code 600 means directory is empty, not an error
    if (local_error == 600) {
        // Empty directory - return 0 size
        if (list) string_list_free(list);
        return 0;
    }
    
    if (list != NULL && local_error == 0) {
        // It's a directory
        
        // Process directory entries
        char name[PATH_MAX];
        char sub_path[PATH_MAX];
        
        for (size_t i = 0; i < list->count; i++) {
            const char* item = list->items[i];
            if (!item) continue;
            
            const char* name_start = NULL;
            int is_dir = 0;
            
            // Parse the item
            if (strncmp(item, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
                name_start = item + DIR_PREFIX_LEN;
                is_dir = 1;
            } else if (strncmp(item, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
                name_start = item + FILE_PREFIX_LEN;
            } else {
                continue;
            }
            
            if (name_start) {
                size_t name_len = strlen(name_start);
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Skip hidden files if not showing all
                if (show_all || name[0] != '.') {
                    // Build sub-path
                    if (strcmp(path, "/") == 0) {
                        snprintf(sub_path, sizeof(sub_path), "/%s", name);
                    } else {
                        snprintf(sub_path, sizeof(sub_path), "%s/%s", path, name);
                    }
                    
                    if (is_dir) {
                        // Recursively calculate directory size
                        int sub_error = 0;
                        int64_t sub_size = calculate_size_with_print(sub_path, depth + 1, &sub_error, print_entries);
                        total_size += sub_size;
                    } else {
                        // Get file size
                        int64_t sub_size = sfx_getSize(sub_path);
                        if (sub_size >= 0) {
                            total_size += sub_size;
                            
                            // Print individual file if -a is set and we're printing entries
                            if (print_entries && show_all) {
                                char size_str[64];
                                format_size(sub_size, size_str, sizeof(size_str));
                                printf("%s\t%s\n", size_str, sub_path);
                            }
                        }
                    }
                }
            }
        }
        
        string_list_free(list);
    } else {
        // Not a directory, try as a file
        int64_t file_size = sfx_getSize(path);
        if (file_size >= 0) {
            total_size = file_size;
        } else {
            // Error accessing path (only report if not empty directory)
            if (error && local_error != 600) *error = local_error;
            return 0;
        }
    }
    
    // Print directory entry if we're printing entries and not summarizing
    if (print_entries && !summarize) {
        char size_str[64];
        format_size(total_size, size_str, sizeof(size_str));
        printf("%s\t%s\n", size_str, path);
    }
    
    return total_size;
}


int main(int argc, char *argv[]) {
    int opt;
    int option_index = 0;
    int result = 0;
    int64_t grand_total = 0;
    int path_count = 0;
    
    // Command line options
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"bytes", no_argument, 0, 'b'},
        {"total", no_argument, 0, 'c'},
        {"max-depth", required_argument, 0, 'd'},
        {"human-readable", no_argument, 0, 'h'},
        {"summarize", no_argument, 0, 's'},
        {"drive", required_argument, 0, 1000},
        {"partition", required_argument, 0, 'p'},
        {"password", required_argument, 0, 'P'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 1001},
        {0, 0, 0, 0}
    };
    
    // Read default password if available
    if (sfx_loadDefaultPassword()) {}
    
    while ((opt = getopt_long(argc, argv, "abchkmsp:P:vq", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'b':
                block_size = 1; // bytes
                break;
            case 'c':
                show_total = 1;
                break;
            case 'd':
                // --max-depth (long option only)
                max_depth = atoi(optarg);
                if (max_depth < 0) {
                    fprintf(stderr, "Error: max-depth must be non-negative\n");
                    print_usage(argv[0]);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'h':
                human_readable = 1;
                break;
            case 'k':
                block_size = 2; // KB (1024-byte blocks)
                break;
            case 'm':
                block_size = 3; // MB
                break;
            case 's':
                summarize = 1;
                if (max_depth < 0) {
                    max_depth = 0; // Summarize implies max-depth=0
                }
                break;
            case 'p':
                sfx_setPartition(atoi(optarg));
                break;
            case 'P':
                sfx_setPassword(optarg);
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 1000: // --drive
                if (optarg) {
                    sfx_setDrive(optarg);
                }
                break;
            case 1001: // --help
                print_usage(argv[0]);
                exit(EXIT_SUCCESS);
            default:
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
        }
    }
    
    // Handle non-option arguments (paths)
    if (optind >= argc) {
        // No paths specified, use root
        path_count = 1;
        
        // Connect to drive
        if (!sfx_start()) {
            exit(EXIT_FAILURE);
        }
        
        // Process root
        int print_flag = summarize ? 0 : 1;
        int64_t size = calculate_size_with_print("/", 0, &result, print_flag);
        if (result != 0) {
            fprintf(stderr, "Error accessing / (error code: %d, %s)\n", 
                    result, getErrorName(result));
            sfx_stop();
            exit(EXIT_FAILURE);
        }
        
        // If summarizing, print the total
        if (summarize) {
            char size_str[64];
            format_size(size, size_str, sizeof(size_str));
            printf("%s\t/\n", size_str);
        }
        
        if (show_total) {
            grand_total = size;
        }
    } else {
        // Connect to drive
        if (!sfx_start()) {
            exit(EXIT_FAILURE);
        }
        
        // Process each path
        for (int i = optind; i < argc; i++) {
            int path_error = 0;
            int print_flag = summarize ? 0 : 1;
            int64_t size = calculate_size_with_print(argv[i], 0, &path_error, print_flag);
            
            if (path_error != 0) {
                fprintf(stderr, "Error accessing %s (error code: %d, %s)\n", 
                        argv[i], path_error, getErrorName(path_error));
                result = -1;
                continue;
            }
            
            // If summarizing, print the total
            if (summarize) {
                char size_str[64];
                format_size(size, size_str, sizeof(size_str));
                printf("%s\t%s\n", size_str, argv[i]);
            }
            
            if (show_total) {
                grand_total += size;
            }
            path_count++;
        }
    }
    
    // Print grand total if requested
    if (show_total && path_count > 1) {
        char total_str[64];
        format_size(grand_total, total_str, sizeof(total_str));
        printf("%s\ttotal\n", total_str);
    }
    
    // Disconnect
    sfx_stop();
    
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

