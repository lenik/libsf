#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <fcntl.h>
#include <time.h>

// Function pointer types matching the exported functions
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef int (*SFCreateFunc)(const char * szFileName);
typedef int (*SFOpenFunc)(const char * szFileName);
typedef int (*SFCloseFunc)(int fd);
typedef unsigned int (*SFWriteFunc)(int fd, unsigned char *p_buffer, unsigned int i_len);
typedef unsigned int (*SFReadFunc)(int fd, unsigned char *p_buffer, unsigned int i_len);
typedef int (*SFNewDirFunc)(const char * szDir);
typedef unsigned int (*SFGetAttrExFunc)(const char * szFileName);
typedef int64_t (*SFGetSizeFunc)(int fd);
typedef int (*SFDeleteFunc)(const char * szFileName);
typedef int (*SFDiskGetDrivesFunc)(char * szDrives, int nBufferLength);

// External function declarations for the actual exported functions
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern int SFCreate(const char * szFileName);
extern int SFOpen(const char * szFileName);
extern int SFClose(int fd);
extern unsigned int SFWrite(int fd, unsigned char *p_buffer, unsigned int i_len);
extern unsigned int SFRead(int fd, unsigned char *p_buffer, unsigned int i_len);
extern int SFNewDir(const char * szDir);
extern unsigned int SFGetAttrEx(const char * szFileName);
extern int64_t SFGetSize(int fd);
extern int SFDelete(const char * szFileName);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#define BUFFER_SIZE 4096
#define MAX_PATH 512
#define FILE_ATTR_DIR 0x00000010
#define MAX_DRIVES 256

// Global variables for options
char password[256] = {0};
int use_password = 0;
int verbose = 0; // -v option
char drive_name[256] = {0};
int use_specific_drive = 0;
int delete_extras = 0; // --delete option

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
    if (verbose) {
        printf("Available drives: %d\n", count);
    }
    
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
        if (verbose) {
            printf("Opening drive %s with password...\n", drive);
        }
        result = SFDiskOpen(drive, password);
    } else {
        if (verbose) {
            printf("Opening drive %s without password...\n", drive);
        }
        result = SFDiskOpen(drive, NULL);
    }
    
    if (result != 0) {
        printf("Failed to open drive %s (error code: %d)\n", drive, result);
        return -1;
    }
    
    if (verbose) {
        printf("Successfully opened drive %s\n", drive);
    }
    return 0;
}

// Function to create directory on SF storage
int create_directory(const char* dir_path) {
    int result = SFNewDir(dir_path);
    if (result != 0) {
        printf("Warning: Failed to create directory %s (error code: %d)\n", dir_path, result);
        return -1;
    }
    return 0;
}

// Function to compare file sizes
int compare_file_sizes(const char* local_path, const char* sf_path) {
    struct stat local_stat;
    int sf_fd = -1;
    int64_t sf_size = 0;
    
    // Get local file size
    if (stat(local_path, &local_stat) != 0) {
        return -1; // Error accessing local file
    }
    
    // Get SF file size
    sf_fd = SFOpen(sf_path);
    if (sf_fd < 0) {
        return -1; // SF file doesn't exist or can't be opened
    }
    
    sf_size = SFGetSize(sf_fd);
    SFClose(sf_fd);
    
    // Compare sizes
    return (local_stat.st_size == sf_size) ? 0 : 1;
}

// Function to copy a single file
int copy_file(const char* src_path, const char* dest_path) {
    FILE* src_file = NULL;
    int dest_fd = -1;
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned int bytes_written;
    int result = 0;
    
    if (verbose) {
        printf("Copying %s to %s...\n", src_path, dest_path);
    }
    
    // Open source file
    src_file = fopen(src_path, "rb");
    if (!src_file) {
        printf("Error: Cannot open source file %s: %s\n", src_path, strerror(errno));
        return -1;
    }
    
    // Create destination file
    dest_fd = SFCreate(dest_path);
    if (dest_fd < 0) {
        printf("Error: Cannot create destination file %s (error code: %d)\n", dest_path, dest_fd);
        fclose(src_file);
        return -1;
    }
    
    // Copy data
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, src_file)) > 0) {
        bytes_written = SFWrite(dest_fd, buffer, bytes_read);
        if (bytes_written != bytes_read) {
            printf("Error: Failed to write to destination file %s\n", dest_path);
            result = -1;
            break;
        }
    }
    
    // Close files
    if (src_file) {
        fclose(src_file);
    }
    
    if (dest_fd >= 0) {
        SFClose(dest_fd);
    }
    
    if (result == 0 && verbose) {
        printf("Successfully copied %s to %s\n", src_path, dest_path);
    }
    
    return result;
}

// Function to synchronize a single file
int sync_file(const char* local_path, const char* sf_path) {
    // Check if file exists on SF storage and compare sizes
    unsigned int attr = SFGetAttrEx(sf_path);
    
    if (attr != (unsigned int)-1) {
        // File exists on SF storage, compare sizes
        if (compare_file_sizes(local_path, sf_path) == 0) {
            // Files are identical, skip
            if (verbose) {
                printf("Skipping %s (identical)\n", local_path);
            }
            return 0;
        } else {
            // Files are different, delete the old one
            if (verbose) {
                printf("Updating %s (different)\n", local_path);
            }
            SFDelete(sf_path);
        }
    } else {
        if (verbose) {
            printf("Copying new file %s\n", local_path);
        }
    }
    
    // Copy the file
    return copy_file(local_path, sf_path);
}

// Function to delete extra files in destination that don't exist in source
int delete_extra_files(const char* local_dir, const char* sf_dir) {
    char* file_list = malloc(BUFFER_SIZE);
    char local_path[MAX_PATH];
    char sf_path[MAX_PATH];
    
    if (!file_list) {
        printf("Memory allocation failed\n");
        return -1;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list from SF storage
    int result = SFGetFileList(sf_dir, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        printf("Error accessing directory: %s\n", sf_dir);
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
            
            snprintf(local_path, sizeof(local_path), "%s/%s", local_dir, name);
            snprintf(sf_path, sizeof(sf_path), "%s/%s", sf_dir, name);
            
            // Check if the file exists in the local directory
            struct stat local_stat;
            if (stat(local_path, &local_stat) != 0) {
                // File doesn't exist in local directory, delete it from SF storage
                if (verbose) {
                    printf("Deleting extra %s from destination\n", sf_path);
                }
                SFDelete(sf_path);
            } else if (is_dir && S_ISDIR(local_stat.st_mode) && delete_extras) {
                // If it's a directory and --delete is enabled, recursively check subdirectory
                delete_extra_files(local_path, sf_path);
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

// Function to synchronize directory recursively
int sync_directory_recursive(const char* local_dir, const char* sf_dir) {
    DIR* dir = NULL;
    struct dirent* entry;
    char local_path[MAX_PATH];
    char sf_path[MAX_PATH];
    
    // Create destination directory if it doesn't exist
    unsigned int attr = SFGetAttrEx(sf_dir);
    if (attr == (unsigned int)-1) {
        // Directory doesn't exist, create it
        create_directory(sf_dir);
    } else if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        printf("Error: %s exists but is not a directory\n", sf_dir);
        return -1;
    }
    
    // Open local directory
    dir = opendir(local_dir);
    if (!dir) {
        printf("Error: Cannot open local directory %s: %s\n", local_dir, strerror(errno));
        return -1;
    }
    
    // Process each entry
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Build full paths
        snprintf(local_path, sizeof(local_path), "%s/%s", local_dir, entry->d_name);
        snprintf(sf_path, sizeof(sf_path), "%s/%s", sf_dir, entry->d_name);
        
        struct stat statbuf;
        if (stat(local_path, &statbuf) != 0) {
            printf("Error: Cannot access %s: %s\n", local_path, strerror(errno));
            continue;
        }
        
        if (S_ISDIR(statbuf.st_mode)) {
            // Recursive directory sync
            sync_directory_recursive(local_path, sf_path);
        } else if (S_ISREG(statbuf.st_mode)) {
            // Regular file sync
            sync_file(local_path, sf_path);
        }
    }
    
    closedir(dir);
    
    // If --delete option is enabled, delete extra files in destination
    if (delete_extras) {
        delete_extra_files(local_dir, sf_dir);
    }
    
    return 0;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [-v] [--delete] [-p password] [-b drive] <localdir> <destdir>\n", program_name);
    printf("\nOptions:\n");
    printf("  -v               Verbose output\n");
    printf("  --delete         Delete extra files in destination\n");
    printf("  -p <password>    Password to access the device\n");
    printf("  -b <drive>       Specify drive to use\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s ./local_dir /sf_dir\n", program_name);
    printf("  %s -v ./local_dir /sf_dir\n", program_name);
    printf("  %s -p secret ./local_dir /sf_dir\n", program_name);
    printf("  %s --delete ./local_dir /sf_dir\n", program_name);
    printf("  %s -b /dev/sdb1 ./local_dir /sf_dir\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[MAX_DRIVES] = {0};
    char* local_dir = NULL;
    char* dest_dir = NULL;
    
    // Parse command line options
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "--delete") == 0) {
            delete_extras = 1;
        } else if (strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) {
                use_password = 1;
                strncpy(password, argv[i + 1], sizeof(password) - 1);
                password[sizeof(password) - 1] = '\0';
                i++; // Skip the next argument
            }
        } else if (strcmp(argv[i], "-b") == 0) {
            if (i + 1 < argc) {
                use_specific_drive = 1;
                strncpy(drive_name, argv[i + 1], sizeof(drive_name) - 1);
                drive_name[sizeof(drive_name) - 1] = '\0';
                i++; // Skip the next argument
            }
        } else if (strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (argv[i][0] != '-') {
            // Positional arguments
            break;
        } else {
            printf("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    // Check minimum arguments (local directory, destination directory)
    if (argc - i < 2) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Get arguments
    local_dir = argv[i];
    dest_dir = argv[i + 1];
    
    // Check if local directory exists
    struct stat statbuf;
    if (stat(local_dir, &statbuf) != 0) {
        printf("Error: Cannot access local directory %s: %s\n", local_dir, strerror(errno));
        return 1;
    }
    
    if (!S_ISDIR(statbuf.st_mode)) {
        printf("Error: %s is not a directory\n", local_dir);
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
    
    // Synchronize directories
    int result = sync_directory_recursive(local_dir, dest_dir);
    
    // Close the drive
    SFDiskClose();
    
    return result == 0 ? 0 : 1;
}