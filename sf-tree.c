#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>   // For verbose logging
#include <getopt.h>

#include "sf-api.h"
#include "logging.h"

#define BUFFER_SIZE 4096
#define MAX_DRIVES 32
#define MAX_DEPTH 100

// Constants for file list parsing
static const char* const DIR_HEAD = "/";
static const char* const FILE_HEAD = ">";
static const char* const DIR_PREFIX = "/=";
static const char* const FILE_PREFIX = ">=";
static const char* const HEAD_SEPARATOR = "=";
static const char* const ITEM_SEPARATOR = "::";
static const int DIR_HEAD_LEN = 1;
static const int FILE_HEAD_LEN = 1;
static const int HEAD_SEPARATOR_LEN = 1;
static const int DIR_PREFIX_LEN = DIR_HEAD_LEN + HEAD_SEPARATOR_LEN;
static const int FILE_PREFIX_LEN = FILE_HEAD_LEN + HEAD_SEPARATOR_LEN;
static const int ITEM_SEPARATOR_LEN = 2;

// Global variables for options
static int show_hidden = 0;
static int max_depth = -1;  // -1 means no limit
static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
static int partition_number = 0;          // Partition number (default: 0)
static int use_specific_partition = 0;    // Flag indicating if specific partition was specified

// Function prototypes
int get_first_drive(char* drive, size_t drive_size);
int open_drive(const char* drive);

// Try to read password from $HOME/.sfpass
void read_default_password() {
    char* home_dir = getenv("HOME");
    if (!home_dir) {
        return;
    }
    
    char sfpass_path[256];
    snprintf(sfpass_path, sizeof(sfpass_path), "%s/.sfpass", home_dir);
    
    FILE* f = fopen(sfpass_path, "r");
    if (!f) {
        return;
    }
    
    if (fgets(password, sizeof(password), f)) {
        // Remove trailing newline if present
        char* newline = strchr(password, '\n');
        if (newline) {
            *newline = '\0';
        }
        use_password = 1;
    }
    
    fclose(f);
}

// Function to get first available drive
int get_first_drive(char* drive, size_t drive_size) {
    // Set driver model before enumerating drives
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Get drive count
    int count = SFDiskGetCount();
    if (count <= 0) {
        fprintf(stderr, "No drives available\n");
        return -1;
    }
    
    logmesg_fmt("Found %d available drives\n", count);
    
    // Get drive list
    char drives[MAX_DRIVES * 4]; // Assuming max 32 drives with max 4 chars each
    int result = SFDiskGetDrives(drives, sizeof(drives));
    
    // Check if drive list is empty
    if (result <= 0) {
        fprintf(stderr, "Empty drive list\n");
        return -1;
    }
    
    // Null terminate the drive list string
    drives[result] = '\0';
    
    logmesg_fmt("Drive list: %s\n", drives);
    
    // Extract first drive
    char* first_drive = strtok(drives, ",");
    if (!first_drive) {
        fprintf(stderr, "Failed to parse drive list\n");
        return -1;
    }
    
    strncpy(drive, first_drive, drive_size - 1);
    drive[drive_size - 1] = '\0';
    
    logmesg_fmt("Using first available drive: %s\n", drive);
    
    return 0;
}

// Open drive with password if needed
int open_drive(const char* drive) {
    // Set driver model before opening drive
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    logmesg_fmt("Opening drive %s\n", drive);
    
    int result;
    if (use_password) {
        result = SFDiskOpen(drive, password);
    } else {
        result = SFDiskOpen(drive, NULL);
    }
    
    if (result != 0) {
        fprintf(stderr, "Failed to open drive %s (error code: %d, %s)\n", drive, result, getErrorName(result));
        return -1;
    }
    
    logmesg_fmt("Successfully opened drive %s\n", drive);
    
    return 0;
}

// Function to print directory tree with partition support
void print_tree(const char* path, int depth, int is_last[]) {
    char* file_list = malloc(BUFFER_SIZE);
    char full_path[MAX_PATH];
    char name[256];  // Declaration of 'name' variable to store file/directory names
    char* current_pos = NULL;
    char* next_item = NULL;
    int i;
    
    // Check depth limit
    if (max_depth != -1 && depth > max_depth) {
        free(file_list);
        return;
    }

    if (!file_list) {
        printf("Memory allocation failed\n");
        return;
    }

    // Set separators for the file list format
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    loglog_fmt("Getting file list for path: %s\n", path);
    
    // Get the file list
    int result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result <= 0) {
        // Print error but continue with indentation
        for (i = 0; i < depth; i++) {
            if (i == depth - 1) {
                printf("%s", is_last[i] ? "`-- " : "|-- ");
            } else {
                printf("%s", is_last[i] ? "    " : "|   ");
            }
        }
        printf("[Error accessing: %s (error code: %d, %s)]\n", path, result, getErrorName(result));
        free(file_list);
        return;
    }

    // Make sure the string is null-terminated
    file_list[result] = '\0';
    // printf("List: %s\n", file_list);

    current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory
            is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            // File
            is_dir = 0; 
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                next_item = item_end + ITEM_SEPARATOR_LEN;
            } else {
                name_len = strlen(name_start);
                next_item = NULL;
            }
            
            // Skip hidden files if not requested
            if (!show_hidden && name_start[0] == '.') {
                current_pos = next_item;
                continue;
            }
            
            // Print indentation
            for (i = 0; i < depth; i++) {
                if (i == depth - 1) {
                    printf("%s", item_end ? "|-- " : "`-- ");
                } else {
                    printf("%s", is_last[i] ? "    " : "|   ");
                }
            }
            
            // Print the name
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            printf("%s", name);
            if (is_dir)
                printf("/");
            printf("\n");
            
            // If it's a directory, recurse into it
            if (is_dir) {
                // Build full path with proper separator handling
                const char* sep = (path[strlen(path)-1] == '\\' || path[strlen(path)-1] == '/') ? "" : "/";
                
                snprintf(full_path, sizeof(full_path), "%s%s%s", path, sep, name);
                
                logdebug_fmt("Entering directory: %s\n", full_path);
                
                // Update is_last array for the next recursion level
                is_last[depth] = (item_end == NULL); // Last item
                
                // Recurse
                print_tree(full_path, depth + 1, is_last);
            }
        }
        
        current_pos = next_item;
    }
    
    free(file_list);
}

// Function to list available drives
int list_drives() {
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count > 0) {
        char drives[MAX_DRIVES] = {0};
        int result = SFDiskGetDrives(drives, sizeof(drives) - 1);
        if (result == 0) {
            printf("Drive list: %s\n", drives);
        } else {
            printf("Failed to get drive list\n");
            return -1;
        }
    }
    
    return count;
}

// Function to open a drive with optional password

void print_usage(const char* program_name) {
    printf("Usage: %s [options] [path]\n", program_name);
    printf("List contents of SF storage device in tree format\n\n");
    printf("Options:\n");
    printf("  -a               Show hidden files\n");
    printf("  -d <num>         Limit depth to num levels\n");
    printf("  -P <password>    Password to access the device\n");
    printf("  -p <partition>   Partition number (default: 0)\n");
    printf("  -b <drive>       Drive to use (default: first available)\n");
    printf("  -l               List available drives\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nIf -P is not specified, the program will try to read the password from $HOME/.sfpass\n");
}

// Function definitions for missing utilities
void set_password_value(const char* pwd) {
    if (pwd) {
        use_password = 1;
        strncpy(password, pwd, sizeof(password) - 1);
        password[sizeof(password) - 1] = '\0';
    }
}

void set_drive_name(const char* drive) {
    if (drive) {
        use_specific_drive = 1;
        strncpy(drive_name, drive, sizeof(drive_name) - 1);
        drive_name[sizeof(drive_name) - 1] = '\0';
    }
}

const char* get_drive_name(void) {
    return drive_name;
}

int get_use_specific_drive(void) {
    return use_specific_drive;
}

int main(int argc, char* argv[]) {
    char drive[32] = {0};
    char* root_path = "/";
    int is_last[MAX_DEPTH] = {0};
    int list_only = 0;
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    logmesg("Starting sf-tree utility");
    
    // Parse command line options
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-a") == 0) {
            show_hidden = 1;
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            max_depth = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-P") == 0 && i + 1 < argc) {
            use_password = 1;
            strncpy(password, argv[++i], sizeof(password) - 1);
            password[sizeof(password) - 1] = '\0';
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            partition_number = atoi(argv[++i]);
            use_specific_partition = 1;
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            use_specific_drive = 1;
            strncpy(drive_name, argv[++i], sizeof(drive_name) - 1);
            drive_name[sizeof(drive_name) - 1] = '\0';
        } else if (strcmp(argv[i], "-l") == 0) {
            list_only = 1;
        } else if (strcmp(argv[i], "-v") == 0) {
            log_more();
        } else if (strcmp(argv[i], "-q") == 0) {
            log_less();
        } else if (strncmp(argv[i], "-q", 2) == 0) {
            // Handle multiple q's like -qqq
            char *qq = argv[i];
            while (*qq == '-') qq++;
            while (*qq == 'q') {
                log_less();
                qq++;
            }
        } else if (argv[i][0] == '-' && strlen(argv[i]) > 1) {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        } else {
            // This is the path argument
            root_path = argv[i];
        }
    }
    
    // Handle list only option
    if (list_only) {
        logmesg("Listing available drives");
        return list_drives() >= 0 ? 0 : 1;
    }
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!use_password) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    logmesg_fmt("Using path: %s\n", root_path);
    
    // Determine which drive to use
    if (use_specific_drive) {
        strncpy(drive, drive_name, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        // Get the first available drive
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            return 1;
        }
        printf("Using first available drive: %s\n", drive);
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Print the tree with partition prefix
    char partitioned_path[MAX_PATH];
    snprintf(partitioned_path, sizeof(partitioned_path), "%d:%s", partition_number, root_path);
    printf("%s:%s\n", drive, partitioned_path);
    print_tree(partitioned_path, 0, is_last);
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection\n");
    
    return 0;
}
