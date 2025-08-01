#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "sf-api.h"
#include "sf-utils.h"

#define BUFFER_SIZE 4096

// Private global variables
static char current_path[MAX_PATH] = "0:\\";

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
    
    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    int result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        fprintf(stderr, "Failed to get file list\n");
        free(file_list);
        return;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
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
            
            // Print the file info
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            print_file_info(name, item_is_dir);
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
    
    free(file_list);
}

// Function to delete a file
static void delete_file(const char* path) {
    int result = SFDelete(path);
    if (result != 0) {
        fprintf(stderr, "Failed to delete file: %s\n", path);
    } else {
        printf("Deleted: %s\n", path);
    }
}

// Function to rename a file
static void rename_file(const char* old_path, const char* new_path) {
    int result = SFRename(old_path, new_path);
    if (result != 0) {
        fprintf(stderr, "Failed to rename file: %s -> %s\n", old_path, new_path);
    } else {
        printf("Renamed: %s -> %s\n", old_path, new_path);
    }
}

// Function to format a drive
static void format_drive(const char* path) {
    printf("Formatting drive %s...\n", path);
    int result = SFFormat(path);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive: %s\n", path);
    } else {
        printf("Drive formatted successfully\n");
    }
}

// Function to set drive password
static void set_drive_password(const char* password) {
    int result = SFDiskSetPassword(password);
    if (result != 0) {
        fprintf(stderr, "Failed to set drive password\n");
    } else {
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
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            set_drive_name(argv[++i]);
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            set_password_value(argv[++i]);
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
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        read_default_password();
    }
    
    // Get drive to use
    char drive[256];
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            return 1;
        }
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Set current path
    snprintf(current_path, sizeof(current_path), "%s:\\", drive);
    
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
            list_directory(current_path);
        } else if (strncmp(command, "delete ", 7) == 0) {
            char* file = command + 7;
            char full_path[MAX_PATH];
            snprintf(full_path, sizeof(full_path), "%s%s", current_path, file);
            delete_file(full_path);
        } else if (strncmp(command, "rename ", 7) == 0) {
            char* args = command + 7;
            char* old_name = strtok(args, " ");
            char* new_name = strtok(NULL, " ");
            
            if (old_name && new_name) {
                char old_path[MAX_PATH];
                char new_path[MAX_PATH];
                snprintf(old_path, sizeof(old_path), "%s%s", current_path, old_name);
                snprintf(new_path, sizeof(new_path), "%s%s", current_path, new_name);
                rename_file(old_path, new_path);
            } else {
                printf("Usage: rename <old_name> <new_name>\n");
            }
        } else if (strcmp(command, "pwd") == 0) {
            printf("%s\n", current_path);
        } else if (strcmp(command, "format") == 0) {
            format_drive(current_path);
        } else if (strncmp(command, "setpass ", 8) == 0) {
            char* password = command + 8;
            set_drive_password(password);
        } else if (strcmp(command, "quit") == 0) {
            break;
        } else if (strcmp(command, "help") == 0) {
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
    printf("Exited SF Storage Explorer\n");
    
    return 0;
}



