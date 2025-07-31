#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

// Function pointer types matching the exported functions
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef unsigned int (*SFGetAttrExFunc)(const char * szFileName);

// External function declarations for the actual exported functions
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern unsigned int SFGetAttrEx(const char * szFileName);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#define BUFFER_SIZE 4096
#define MAX_PATH 512
#define MAX_DRIVES 256

// Global variables for options
char password[256] = {0};
int use_password = 0;
int show_all = 0;  // -a option
int long_format = 0; // -l option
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

// Function to check device availability
int check_device_availability() {
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    return 0;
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

// Function to list a single file or directory
int list_file(const char* filepath) {
    unsigned int attr = SFGetAttrEx(filepath);
    
    // Check if file exists (simplified check)
    if (attr == (unsigned int)-1) {
        printf("sf-ls: cannot access '%s': No such file or directory\n", filepath);
        return -1;
    }
    
    // Check if it's a directory
    int is_dir = (attr & 0x00000010) == 0x00000010; // FILE_ATTR_DIR
    
    if (is_dir) {
        // List directory contents
        char* file_list = malloc(BUFFER_SIZE);
        if (!file_list) {
            printf("Memory allocation failed\n");
            return -1;
        }
        
        // Set separators for the file list format
        SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
        
        // Get the file list
        int result = SFGetFileList(filepath, file_list, BUFFER_SIZE - 1);
        if (result != 0) {
            printf("Error accessing directory: %s\n", filepath);
            free(file_list);
            return -1;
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
                
                // Skip hidden files if not requested
                if (!show_all && name_start[0] == '.') {
                    continue;
                }
                
                // Print the name
                char name[256];
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                if (long_format) {
                    print_file_long(name, item_is_dir);
                } else {
                    printf("%s\n", name);
                }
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
    } else {
        // Single file
        char* filename = strrchr(filepath, '/');
        if (filename) {
            filename++; // Skip the '/'
        } else {
            filename = (char*)filepath;
        }
        
        // Skip hidden files if not requested
        if (!show_all && filename[0] == '.') {
            return 0; // Silently skip
        }
        
        if (long_format) {
            print_file_long(filename, 0);
        } else {
            printf("%s\n", filename);
        }
    }
    
    return 0;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <files>...\n", program_name);
    printf("\nOptions:\n");
    printf("  -a               Include hidden files\n");
    printf("  -l               Long format (like ls -l)\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -b <drive>       Specify drive to use\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s /\n", program_name);
    printf("  %s -a /hidden_dir\n", program_name);
    printf("  %s -l /dir\n", program_name);
    printf("  %s -p secret file.txt\n", program_name);
    printf("  %s -b /dev/sdb1 /\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char* drive = NULL;
    int file_start = -1;
    int file_count = 0;
    int i;
    int result = 0;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "alp:b:h")) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'l':
                long_format = 1;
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
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Check minimum arguments (at least one file)
    if (argc - optind < 1) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Calculate file arguments
    file_start = optind;
    file_count = argc - optind;
    
    if (file_count <= 0) {
        printf("Error: No files specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Check device availability
    if (check_device_availability() != 0) {
        return 1;
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // List each file/directory
    for (i = 0; i < file_count; i++) {
        char* filepath = argv[file_start + i];
        
        if (file_count > 1) {
            printf("\n%s:\n", filepath);
        }
        
        if (list_file(filepath) != 0) {
            result = 1;
        }
    }
    
    // Close the drive
    SFDiskClose();
    
    return result;
}