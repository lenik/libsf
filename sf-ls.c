#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "sf-api.h"
#include "logging.h"

#define BUFFER_SIZE 4096

// Global variables for options
static int show_all = 0;  // -a option
static int long_format = 0; // -l option
char password[256] = {0};
int use_password = 0;
char drive_name[256] = {0};
int use_specific_drive = 0;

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

// Get first available drive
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
    char drives[128]; // Assuming max 32 drives with max 4 chars each
    if (SFDiskGetDrives(drives, sizeof(drives)) != 0) {
        fprintf(stderr, "Failed to get drive list\n");
        return -1;
    }
    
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
        fprintf(stderr, "Failed to open drive %s (error code: %d)\n", drive, result);
        return -1;
    }
    
    logmesg_fmt("Successfully opened drive %s\n", drive);
    
    return 0;
}

// Function to print file attributes in long format
void print_file_long(const char* filename, int is_dir) {
    // unsigned int attr = SFGetAttrEx(filename);
    // int is_dir = attr & FILE_ATTR_DIR;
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

void set_password_value(const char *pwd) {
    strncpy(password, pwd, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    use_password = 1;
}

void set_drive_name(const char *drive) {
    strncpy(drive_name, drive, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    use_specific_drive = 1;
}

const char* get_password() {
    return password;
}

int get_use_password() {
    return use_password;
}

const char* get_drive_name() {
    return drive_name;
}

int get_use_specific_drive() {
    return use_specific_drive;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [-a] [-l] [-p password] [-b drive] [path]\n", program_name);
    printf("\nOptions:\n");
    printf("  -a               Show all files (including hidden files)\n");
    printf("  -l               Use long format\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -b <drive>       Drive to use (default: first available)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nIf -p is not specified, the program will try to read the password from $HOME/.sfpass\n");
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[256] = {0};
    
    // Set driver mode to USB_SCSI at startup
    int n = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    printf("GetDriverMode: %d\n", n);
    
    n = SFDiskGetCount();
    printf("GetCount: %d\n", n);

    n = SFDiskGetDrives(drive, sizeof(drive));
    printf("GetDrives: %d\n", n);
    printf("drive = %s\n", drive);
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "alp:b:hvq")) != -1) {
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
            case 'b':
                set_drive_name(optarg);
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    logmesg("Starting sf-ls utility");
    
    // If no drive specified, get the first available drive
    if (get_use_specific_drive() == 0) {
        logmesg("No specific drive specified, finding first available drive");
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            fprintf(stderr, "No drives available\n");
            exit(EXIT_FAILURE);
        }
        strncpy(drive_name, drive, sizeof(drive_name) - 1);
        drive_name[sizeof(drive_name) - 1] = '\0';
    } else {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s\n", drive);
    }
    
    // If no password specified, try to read from default location
    if (get_use_password() == 0) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        fprintf(stderr, "Failed to open drive\n");
        exit(EXIT_FAILURE);
    }
    
    // Get current directory or use the one provided as argument
    char path[256] = "/";
    if (optind < argc) {
        strncpy(path, argv[optind], sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        logmesg_fmt("Using path: %s\n", path);
    }
    
    // Get file list
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    
    logmesg_fmt("Getting file list for path: %s\n", path);
    int sf_result = SFGetFileList(path, file_list, BUFFER_SIZE);
    if (sf_result != 0) {
        fprintf(stderr, "Failed to get file list for path: %s (error code: %d)\n", path, sf_result);
        free(file_list);
        SFDiskClose();
        exit(EXIT_FAILURE);
    }
    
    logmesg("Successfully retrieved file list\n");
    
    // Print file list
    if (long_format) {
        print_file_list_long(file_list);
    } else {
        print_file_list(file_list);
    }
    
    free(file_list);
    SFDiskClose();
    logmesg("Closed drive connection\n");
    return 0;
}