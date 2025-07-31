#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "sf-api.h"
#include "sf-utils.h"

#define MAX_DRIVES 256
#define MAX_PATH 512
#define BUFFER_SIZE 4096

// Global variables for options
static int show_all = 0;  // -a option
static int long_format = 0; // -l option

// Function to print file attributes in long format
void print_file_long(const char* filename, int is_dir) {
    unsigned int attr = SFGetAttrEx(filename);
    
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
    if (is_dir) {
        printf("       0");
    } else {
        printf("     ???");
    }
    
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
void print_file_list(char* file_list) {
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            item_is_dir = 0;
            name_start = current_pos + 6;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, "<item>");
            if (item_end) {
                name_len = item_end - name_start;
                current_pos = item_end + strlen("<item>");
            } else {
                name_len = strlen(name_start);
                current_pos = NULL;
            }
            
            // Skip hidden files if not requested
            if (!show_all && name_start[0] == '.') {
                continue;
            }
            
            // Print the name
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            printf("%s\n", name);
        } else {
            // Move to next item
            char* item_end = strstr(current_pos, "<item>");
            if (item_end) {
                current_pos = item_end + strlen("<item>");
            } else {
                break;
            }
        }
    }
}

// Function to print file list in long format
void print_file_list_long(char* file_list) {
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            item_is_dir = 0;
            name_start = current_pos + 6;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, "<item>");
            if (item_end) {
                name_len = item_end - name_start;
                current_pos = item_end + strlen("<item>");
            } else {
                name_len = strlen(name_start);
                current_pos = NULL;
            }
            
            // Skip hidden files if not requested
            if (!show_all && name_start[0] == '.') {
                continue;
            }
            
            // Print the name
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            print_file_long(name, item_is_dir);
        } else {
            // Move to next item
            char* item_end = strstr(current_pos, "<item>");
            if (item_end) {
                current_pos = item_end + strlen("<item>");
            } else {
                break;
            }
        }
    }
}

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <files>...\n", program_name);
    printf("\nOptions:\n");
    printf("  -a               Include hidden files\n");
    printf("  -l               Long format (like ls -l)\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -d <drive>       Specify drive to use\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s /\n", program_name);
    printf("  %s -a /hidden_dir\n", program_name);
    printf("  %s -l /dir\n", program_name);
    printf("  %s -p secret file.txt\n", program_name);
    printf("  %s -d /dev/sdb1 /\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[256] = {0};
    int file_start = -1;
    int file_count = 0;
    int i;
    int result = 0;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "alp:d:h")) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'l':
                long_format = 1;
                break;
            case 'p':
                set_password_value(optarg);
                break;
            case 'd':
                set_drive_name(optarg);
                set_use_specific_drive(1);
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // If no drive specified, get the first available drive
    if (get_use_specific_drive() == 0) {
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            fprintf(stderr, "No drives available\n");
            exit(EXIT_FAILURE);
        }
        set_drive_name(drive);
    } else {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    }
    
    // If no password specified, try to read from default location
    if (get_use_password() == 0) {
        read_default_password();
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        exit(EXIT_FAILURE);
    }
    
    // Get current directory or use the one provided as argument
    char path[MAX_PATH] = "/";
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
    
    // Get file list
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    
    int sf_result = SFGetFileList(path, file_list, BUFFER_SIZE);
    if (sf_result != 0) {
        fprintf(stderr, "Failed to get file list for path: %s\n", path);
        free(file_list);
        exit(EXIT_FAILURE);
    }
    
    // Print file list
    if (long_format) {
        print_file_list_long(file_list);
    } else {
        print_file_list(file_list);
    }
    
    free(file_list);
    SFDiskClose();
    return 0;
}