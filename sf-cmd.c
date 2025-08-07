#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "sf-api.h"
#include "logging.h"

#define BUFFER_SIZE 4096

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

// Private global variables
static char current_path[MAX_PATH] = "0:\\";
static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
static int partition_number = 0;
static int use_specific_partition = 0;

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

// Function to print file attributes in long format
static void print_file_info(const char* filename, int is_dir) {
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
    printf(" 1 user group ");
    
    // Print size (using default value)
    if (is_dir) {
        printf("   0 ");
    } else {
        printf("1024 ");
    }
    
    // Print date (using current date)
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%b %d %H:%M", tm_info);
    printf("%s ", time_str);
    
    // Print filename
    printf("%s\n", filename);
}

// Function to list directory contents
static void list_directory(const char* path) {
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        fprintf(stderr, "Memory allocation failed\n");
        return;
    }
    
    logmesg_fmt("Getting file list for path: %s\n", path);
    
    // Set separators for the file list format
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Get the file list
    int result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result <= 0) {
        fprintf(stderr, "Failed to get file list (error code: %d, %s)\n", result, getErrorName(result));
        free(file_list);
        return;
    }
    
    // Make sure the string is null-terminated
    file_list[result] = '\0';
    
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            // File
            item_is_dir = 0;
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        
        if (name_start) {
            char name[256];
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                name_len = strlen(name_start);
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = NULL;
            }
            
            // Print the file info
            print_file_info(name, item_is_dir);
        } else {
            char name[256];
            char* item_end = strstr(current_pos, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
    }
    
    free(file_list);
}

// Function to delete a file
static void delete_file(const char* path) {
    logmesg_fmt("Deleting file: %s\n", path);
    printf("Deleting: %s\n", path);
    int result = SFDelete(path);
    if (result != 0) {
        fprintf(stderr, "Failed to delete file: %s (error code: %d, %s)\n", path, result, getErrorName(result));
    } else {
        logmesg_fmt("Successfully deleted file: %s\n", path);
        printf("Deleted: %s\n", path);
    }
}

// Function to rename a file
static void rename_file(const char* old_path, const char* new_path) {
    logmesg_fmt("Renaming file: %s to %s\n", old_path, new_path);
    printf("Renaming: %s -> %s\n", old_path, new_path);
    int result = SFRename(old_path, new_path);
    if (result != 0) {
        fprintf(stderr, "Failed to rename file: %s -> %s (error code: %d, %s)\n", old_path, new_path, result, getErrorName(result));
    } else {
        logmesg_fmt("Successfully renamed file: %s to %s\n", old_path, new_path);
        printf("Renamed: %s -> %s\n", old_path, new_path);
    }
}

// Function to format a drive
static void format_drive(const char* path) {
    logmesg_fmt("Formatting drive: %s\n", path);
    printf("Formatting drive %s...\n", path);
    int result = SFFormat(path);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive: %s (error code: %d, %s)\n", path, result, getErrorName(result));
    } else {
        logmesg_fmt("Successfully formatted drive: %s\n", path);
        printf("Drive formatted successfully\n");
    }
}

// Function to set drive password
static void set_drive_password(const char* password) {
    logmesg("Setting drive password");
    int result = SFDiskSetPassword(password);
    if (result != 0) {
        fprintf(stderr, "Failed to set drive password (error code: %d, %s)\n", result, getErrorName(result));
    } else {
        logmesg("Successfully set drive password");
        printf("Drive password set successfully\n");
    }
}

// Function to show help
static void show_help(const char* prog_name) {
    printf("SF Storage Explorer (Text Mode)\n");
    printf("Available commands:\n");
    printf("  ls                    - List directory contents\n");
    printf("  delete <file>         - Delete a file or directory\n");
    printf("  rename <old> <new>    - Rename a file or directory\n");
    printf("  pwd                   - Print current path\n");
    printf("  format                - Format the drive\n");
    printf("  setpass <password>    - Set drive password\n");
    printf("  quit                  - Exit the program\n");
    printf("  help                  - Show this help message\n");
}

int main(int argc, char *argv[]) {
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Parse command line options
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            show_help(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            set_drive_name(argv[++i]);
        } else if (strcmp(argv[i], "-P") == 0 && i + 1 < argc) {
            set_password_value(argv[++i]);
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            partition_number = atoi(argv[++i]);
            use_specific_partition = 1;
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
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            show_help(argv[0]);
            return 1;
        } else {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            show_help(argv[0]);
            return 1;
        }
    }

    logmesg("Starting sf-cmd utility");
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    // Get drive to use
    char drive[256];
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s\n", drive);
    } else {
        logmesg("No specific drive specified, finding first available drive");
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            fprintf(stderr, "Failed to find available drive\n");
            return 1;
        }
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        fprintf(stderr, "Failed to open drive\n");
        return 1;
    }
    
    // Set current path with partition number
    snprintf(current_path, sizeof(current_path), "%d:\\", partition_number);
    logmesg_fmt("Current path set to: %s\n", current_path);
    
    // Main command loop
    char command[256];
    printf("SF Storage Explorer (Text Mode). Type 'help' for available commands.\n");
    printf("Current path: %s\n", current_path);
    
    while (1) {
        printf("sf-cmd> ");
        if (!fgets(command, sizeof(command), stdin)) {
            break;
        }
        
        // Remove trailing newline
        char* newline = strchr(command, '\n');
        if (newline) {
            *newline = '\0';
        }
        
        // Parse command
        if (strcmp(command, "ls") == 0) {
            logmesg("Executing 'ls' command");
            list_directory(current_path);
        } else if (strncmp(command, "delete ", 7) == 0) {
            char* file = command + 7;
            char full_path[MAX_PATH];
            snprintf(full_path, sizeof(full_path), "%d:%s%s", partition_number, current_path+2, file);
            delete_file(full_path);
        } else if (strncmp(command, "rename ", 7) == 0) {
            char* args = command + 7;
            char* old_name = strtok(args, " ");
            char* new_name = strtok(NULL, " ");
            
            if (old_name && new_name) {
                char old_path[MAX_PATH];
                char new_path[MAX_PATH];
                snprintf(old_path, sizeof(old_path), "%d:%s%s", partition_number, current_path+2, old_name);
                snprintf(new_path, sizeof(new_path), "%d:%s%s", partition_number, current_path+2, new_name);
                rename_file(old_path, new_path);
            } else {
                printf("Usage: rename <old_name> <new_name>\n");
            }
        } else if (strcmp(command, "pwd") == 0) {
            logmesg("Executing 'pwd' command");
            printf("%s\n", current_path);
        } else if (strcmp(command, "format") == 0) {
            logmesg("Executing 'format' command");
            format_drive(current_path);
        } else if (strncmp(command, "setpass ", 8) == 0) {
            char* new_password = command + 8;
            if (strlen(new_password) > 0) {
                set_drive_password(new_password);
            } else {
                printf("Usage: setpass <password>\n");
            }
        } else if (strcmp(command, "quit") == 0) {
            logmesg("Executing 'quit' command");
            break;
        } else if (strcmp(command, "help") == 0) {
            logmesg("Executing 'help' command");
            show_help(argv[0]);
        } else if (strlen(command) == 0) {
            // Empty command, just show prompt again
            continue;
        } else {
            printf("Unknown command: %s. Type 'help' for available commands.\n", command);
        }
    }
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    printf("Exited SF Storage Explorer\n");
    
    return 0;
}

























