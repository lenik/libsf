#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Function pointer types matching the exported functions
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskGetDrivesFunc)(char * szDrives, int nBufferLength);
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();

// External function declarations for the actual exported functions
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern int SFDiskGetCount();
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();

#define MAX_PATH_DEPTH 100
#define BUFFER_SIZE 4096
#define MAX_DRIVES 256

// Global variables for options
int show_hidden = 0;
int max_depth = -1;  // -1 means no limit
char password[256] = {0};
int use_password = 0;
char drive_name[256] = {0};
int use_specific_drive = 0;

// Function to get the first available drive
int get_first_drive(char* drive, int drive_len) {
    int count = SFDiskGetCount();
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    char drives[MAX_DRIVES] = {0};
    int result = SFDiskGetDrives(drives, sizeof(drives) - 1);
    if (result != 0) {
        printf("Failed to get drive list\n");
        return -1;
    }
    
    // Extract first drive from the list
    char* first_drive = strtok(drives, ";");
    if (first_drive) {
        strncpy(drive, first_drive, drive_len - 1);
        drive[drive_len - 1] = '\0';
        return 0;
    }
    
    printf("No drives found in drive list\n");
    return -1;
}

// Function to print the directory tree with proper indentation
void print_tree(const char* path, int depth, int is_last[]) {
    char* file_list = malloc(BUFFER_SIZE);
    int result;
    char* current_pos;
    char* next_item;
    char full_path[512];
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
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        // Print error but continue with indentation
        for (i = 0; i < depth; i++) {
            if (i == depth - 1) {
                printf("%s", is_last[i] ? "`-- " : "|-- ");
            } else {
                printf("%s", is_last[i] ? "    " : "|   ");
            }
        }
        printf("[Error accessing: %s]\n", path);
        free(file_list);
        return;
    }

    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';

    current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            is_dir = 1;
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            is_dir = 0;
            name_start = current_pos + 6;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, "<item>");
            if (item_end) {
                name_len = item_end - name_start;
                next_item = item_end + strlen("<item>");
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
            printf("%s\n", name);
            
            // If it's a directory, recurse into it
            if (is_dir) {
                // Build full path
                snprintf(full_path, sizeof(full_path), "%s%s%s", 
                        path, 
                        (path[strlen(path)-1] == '\\' || path[strlen(path)-1] == '/') ? "" : "/", 
                        name);
                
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
int open_drive(const char* drive) {
    int result;
    
    if (use_password) {
        printf("Opening drive %s with password...\n", drive);
        result = SFDiskOpen(drive, password);
    } else {
        printf("Opening drive %s without password...\n", drive);
        result = SFDiskOpen(drive, NULL);
    }
    
    if (result != 0) {
        printf("Failed to open drive %s (error code: %d)\n", drive, result);
        return -1;
    }
    
    printf("Successfully opened drive %s\n", drive);
    return 0;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] [<path>]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h               Show this help message\n");
    printf("  -a               Show hidden files\n");
    printf("  -d <max_depth>   Limit directory depth\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -b <drive>       Specify drive to use\n");
    printf("  -l               List available drives\n");
    printf("\nExamples:\n");
    printf("  %s -l                    # List available drives\n", program_name);
    printf("  %s /                    # Show tree for root of first available drive\n", program_name);
    printf("  %s -a /folder           # Show tree including hidden files\n", program_name);
    printf("  %s -d 2 /               # Show tree with max depth of 2\n", program_name);
    printf("  %s -p secret /          # Access first drive with password\n", program_name);
    printf("  %s -b /dev/sdb1 /       # Show tree for specific drive\n", program_name);
}

int main(int argc, char* argv[]) {
    char drive[MAX_DRIVES] = {0};
    char* root_path = "/";
    int is_last[MAX_PATH_DEPTH] = {0};
    int list_only = 0;
    int opt;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "had:p:b:l")) != -1) {
        switch (opt) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'a':
                show_hidden = 1;
                break;
            case 'd':
                max_depth = atoi(optarg);
                break;
            case 'p':
                use_password = 1;
                strncpy(password, optarg, sizeof(password) - 1);
                password[sizeof(password) - 1] = '\0';
                break;
            case 'b':
                use_specific_drive = 1;
                strncpy(drive_name, optarg, sizeof(drive_name) - 1);
                drive_name[sizeof(drive_name) - 1] = '\0';
                break;
            case 'l':
                list_only = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Handle list only option
    if (list_only) {
        return list_drives() >= 0 ? 0 : 1;
    }
    
    // Get path argument
    if (optind < argc) {
        root_path = argv[optind];
    }
    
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
    
    // Print the tree
    printf("%s:%s\n", drive, root_path);
    print_tree(root_path, 0, is_last);
    
    // Close the drive
    SFDiskClose();
    
    return 0;
}