#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>

// Function pointer types matching the exported functions
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef int (*SFOpenReadOnlyFunc)(const char * szFileName);
typedef int (*SFCloseFunc)(int fd);
typedef unsigned int (*SFReadFunc)(int fd, unsigned char *p_buffer, unsigned int i_len);
typedef unsigned int (*SFGetAttrExFunc)(const char * szFileName);
typedef unsigned int (*SFSeekFunc)(int fd, int pos, int nMode);
typedef int (*SFDiskGetDrivesFunc)(char * szDrives, int nBufferLength);

// External function declarations for the actual exported functions
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern int SFOpenReadOnly(const char * szFileName);
extern int SFClose(int fd);
extern unsigned int SFRead(int fd, unsigned char *p_buffer, unsigned int i_len);
extern unsigned int SFGetAttrEx(const char * szFileName);
extern unsigned int SFSeek(int fd, int pos, int nMode);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#define BUFFER_SIZE 4096
#define MAX_PATH 512
#define FILE_ATTR_DIR 0x00000010
#define MAX_DRIVES 256

// Global variables for options
char password[256] = {0};
int use_password = 0;
int recursive = 0; // -R option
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

// Function to create local directory
int create_local_directory(const char* dir_path) {
    struct stat st = {0};
    
    if (stat(dir_path, &st) == -1) {
        // Directory doesn't exist, create it
        if (mkdir(dir_path, 0755) == -1) {
            printf("Error: Cannot create directory %s: %s\n", dir_path, strerror(errno));
            return -1;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        printf("Error: %s exists but is not a directory\n", dir_path);
        return -1;
    }
    
    return 0;
}

// Function to copy a single file from SF storage to local
int copy_file_from_sf(const char* src_path, const char* dest_path) {
    int src_fd = -1;
    FILE* dest_file = NULL;
    unsigned char buffer[BUFFER_SIZE];
    unsigned int bytes_read;
    int result = 0;
    
    printf("Copying %s to %s...\n", src_path, dest_path);
    
    // Open source file on SF storage
    src_fd = SFOpenReadOnly(src_path);
    if (src_fd < 0) {
        printf("Error: Cannot open source file %s on SF storage (error code: %d)\n", src_path, src_fd);
        return -1;
    }
    
    // Create destination file
    dest_file = fopen(dest_path, "wb");
    if (!dest_file) {
        printf("Error: Cannot create destination file %s: %s\n", dest_path, strerror(errno));
        SFClose(src_fd);
        return -1;
    }
    
    // Copy data
    while ((bytes_read = SFRead(src_fd, buffer, BUFFER_SIZE)) > 0) {
        size_t bytes_written = fwrite(buffer, 1, bytes_read, dest_file);
        if (bytes_written != bytes_read) {
            printf("Error: Failed to write to destination file %s\n", dest_path);
            result = -1;
            break;
        }
    }
    
    // Close files
    if (dest_file) {
        fclose(dest_file);
    }
    
    if (src_fd >= 0) {
        SFClose(src_fd);
    }
    
    if (result == 0) {
        printf("Successfully copied %s to %s\n", src_path, dest_path);
    }
    
    return result;
}

// Function to copy directory recursively from SF storage
int copy_directory_recursive(const char* src_dir, const char* dest_dir) {
    char* file_list = malloc(BUFFER_SIZE);
    char src_path[MAX_PATH];
    char dest_path[MAX_PATH];
    
    if (!file_list) {
        printf("Memory allocation failed\n");
        return -1;
    }
    
    // Create local destination directory
    if (create_local_directory(dest_dir) != 0) {
        free(file_list);
        return -1;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    int result = SFGetFileList(src_dir, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        printf("Error accessing directory: %s\n", src_dir);
        free(file_list);
        return -1;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
    char* current_pos = file_list;
    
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
                current_pos = item_end + strlen("<item>");
            } else {
                name_len = strlen(name_start);
                current_pos = NULL;
            }
            
            // Build full paths
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            snprintf(src_path, sizeof(src_path), "%s/%s", src_dir, name);
            snprintf(dest_path, sizeof(dest_path), "%s/%s", dest_dir, name);
            
            if (is_dir) {
                // Recursive directory copy
                if (recursive) {
                    copy_directory_recursive(src_path, dest_path);
                } else {
                    printf("Skipping directory %s (use -R for recursive copy)\n", src_path);
                }
            } else {
                // Regular file copy
                copy_file_from_sf(src_path, dest_path);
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
    return 0;
}

// Function to export files
int export_files(char* source_files[], int source_count, const char* local_dir) {
    int i;
    int result = 0;
    
    // Create local destination directory
    if (create_local_directory(local_dir) != 0) {
        return -1;
    }
    
    for (i = 0; i < source_count; i++) {
        char* src_path = source_files[i];
        char dest_path[MAX_PATH];
        unsigned int attr;
        
        // Get file attributes
        attr = SFGetAttrEx(src_path);
        
        // Check if file exists
        if (attr == (unsigned int)-1) {
            printf("Error: Cannot access source %s: No such file or directory\n", src_path);
            result = -1;
            continue;
        }
        
        // Build destination path
        char* filename = strrchr(src_path, '/');
        if (filename) {
            filename++; // Skip the '/'
        } else {
            filename = src_path;
        }
        
        snprintf(dest_path, sizeof(dest_path), "%s/%s", local_dir, filename);
        
        // Check if it's a directory
        int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
        
        if (is_dir) {
            // Source is a directory
            if (recursive) {
                copy_directory_recursive(src_path, dest_path);
            } else {
                printf("Error: %s is a directory. Use -R option for recursive copy.\n", src_path);
                result = -1;
            }
        } else {
            // Source is a regular file
            copy_file_from_sf(src_path, dest_path);
        }
    }
    
    return result;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [-R] [-p password] <drive> <files>... <localdir>\n", program_name);
    printf("\nOptions:\n");
    printf("  -R               Recursive copy (create subdirs and preserve directory structure)\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s /dev/sdb1 file1.txt file2.txt ./local_dir\n", program_name);
    printf("  %s -R /dev/sdb1 folder1 ./local_backup\n", program_name);
    printf("  %s -p secret /dev/sdb1 file.txt ./secure\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[MAX_DRIVES] = {0};
    char* local_dir = NULL;
    int source_start = -1;
    int source_count = 0;
    int i;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "Rp:b:h")) != -1) {
        switch (opt) {
            case 'R':
                recursive = 1;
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
    
    // Check minimum arguments (at least one source, local directory)
    if (argc - optind < 2) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Find local directory (last argument)
    local_dir = argv[argc - 1];
    
    // Calculate source files
    source_start = optind;
    source_count = argc - optind - 1; // All args except the last one (local directory)
    
    if (source_count <= 0) {
        printf("Error: No source files specified\n");
        print_usage(argv[0]);
        return 1;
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
    
    // Check device availability
    if (check_device_availability() != 0) {
        return 1;
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Export files
    char** source_files = &argv[source_start];
    int result = export_files(source_files, source_count, local_dir);
    
    // Close the drive
    SFDiskClose();
    
    return result == 0 ? 0 : 1;
}