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
#include <stdarg.h>
#include <getopt.h>

#include "sf-api.h"
#include "logging.h"

#define BUFFER_SIZE 4096
#define MAX_DRIVES 32
#define MAX_PATH 1024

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
static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
static int delete_extras = 0; // --delete option
static int partition_number = 0;          // Partition number (default: 0)
static int use_specific_partition = 0;    // Flag indicating if specific partition was specified

// External variables for partition support
extern int partition_number;
extern int use_specific_partition;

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

// Function to check device availability
int check_device_availability() {
    int count = SFDiskGetCount();
    logmesg_fmt("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    return 0;
}

// Function to open a drive with optional password

// Function to create directory on SF storage
int create_directory(const char* dir_path) {
    int result = SFNewDir(dir_path);
    if (result != 0) {
        printf("Warning: Failed to create directory %s (error code: %d, %s)\n", dir_path, result, getErrorName(result));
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
    
    logmesg_fmt("Copying %s to %s...\n", src_path, dest_path);
    
    // Open source file
    src_file = fopen(src_path, "rb");
    if (!src_file) {
        printf("Error: Cannot open source file %s: %s\n", src_path, strerror(errno));
        return -1;
    }
    
    // Create destination file
    dest_fd = SFCreate(dest_path);
    if (dest_fd < 0) {
        printf("Error: Cannot create destination file %s (error code: %d, %s)\n", dest_path, dest_fd, getErrorName(dest_fd));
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
    
    if (result == 0) {
        logmesg_fmt("Successfully copied %s to %s\n", src_path, dest_path);
    }
    
    return result;
}

// Function to synchronize a single file
int sync_file(const char* local_path, const char* sf_path) {
    logmesg_fmt("Syncing %s to %s\n", local_path, sf_path);
    
    // Create partitioned SF path
    char partitioned_sf_path[MAX_PATH];
    snprintf(partitioned_sf_path, sizeof(partitioned_sf_path), "%d:%s", partition_number, sf_path);
    
    // Check if file exists on SF storage and compare sizes
    unsigned int attr = SFGetAttrEx(partitioned_sf_path);
    
    if (attr != (unsigned int)-1) {
        // File exists on SF storage, compare sizes
        if (compare_file_sizes(local_path, partitioned_sf_path) == 0) {
            // Files are identical, skip
            logmesg_fmt("Skipping %s (identical)\n", local_path);
            return 0;
        } else {
            // Files are different, delete the old one
            logmesg_fmt("Updating %s (different)\n", local_path);
            SFDelete(partitioned_sf_path);
        }
    } else {
        logmesg_fmt("Copying new file %s", local_path);
    }
    
    // Copy the file
    return copy_file(local_path, partitioned_sf_path);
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
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Create partitioned SF directory path
    char partitioned_sf_dir[MAX_PATH];
    snprintf(partitioned_sf_dir, sizeof(partitioned_sf_dir), "%d:%s", partition_number, sf_dir);
    
    // Get the file list from SF storage
    int result = SFGetFileList(partitioned_sf_dir, file_list, BUFFER_SIZE - 1);
    if (result <= 0) {
        printf("Error accessing directory: %s (error code: %d, %s)\n", partitioned_sf_dir, result, getErrorName(result));
        free(file_list);
        return -1;
    }
    
    // Make sure the string is null-terminated
    file_list[result] = '\0';
    
    char* current_pos = file_list;
    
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
            char name[256];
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
            
            // Build full paths
            snprintf(local_path, sizeof(local_path), "%s/%s", local_dir, name);
            
            // Build partitioned SF path
            char partitioned_sf_path[MAX_PATH];
            snprintf(partitioned_sf_path, sizeof(partitioned_sf_path), "%d:%s/%s", partition_number, sf_dir, name);
            
            // Check if the file exists in the local directory
            struct stat local_stat;
            if (stat(local_path, &local_stat) != 0) {
                // File doesn't exist in local directory, delete it from SF storage
                logmesg_fmt("Deleting extra %s from destination\n", partitioned_sf_path);
                SFDelete(partitioned_sf_path);
            } else if (is_dir && S_ISDIR(local_stat.st_mode) && delete_extras) {
                // If it's a directory and --delete is enabled, recursively check subdirectory
                delete_extra_files(local_path, partitioned_sf_path);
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
    
    // Create partitioned destination path
    char partitioned_sf_dir[MAX_PATH];
    snprintf(partitioned_sf_dir, sizeof(partitioned_sf_dir), "%d:%s", partition_number, sf_dir);
    
    // Create destination directory if it doesn't exist
    unsigned int attr = SFGetAttrEx(partitioned_sf_dir);
    if (attr == (unsigned int)-1) {
        // Directory doesn't exist, create it
        create_directory(partitioned_sf_dir);
    } else if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        printf("Error: %s exists but is not a directory\n", partitioned_sf_dir);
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
        
        // Build partitioned SF path
        char partitioned_sf_path[MAX_PATH];
        snprintf(partitioned_sf_path, sizeof(partitioned_sf_path), "%d:%s/%s", partition_number, sf_dir, entry->d_name);
        
        struct stat statbuf;
        if (stat(local_path, &statbuf) != 0) {
            printf("Error: Cannot access %s: %s\n", local_path, strerror(errno));
            continue;
        }
        
        if (S_ISDIR(statbuf.st_mode)) {
            // Recursive directory sync
            sync_directory_recursive(local_path, partitioned_sf_path);
        } else if (S_ISREG(statbuf.st_mode)) {
            // Regular file sync
            sync_file(local_path, partitioned_sf_path);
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
    printf("Usage: %s [options] <source> <destination>\n", program_name);
    printf("Synchronize files with an SF storage device\n\n");
    printf("Options:\n");
    printf("  -P <password>    Password for the device\n");
    printf("  -p <partition>   Partition number (default: 0)\n");
    printf("  -b <drive>       Drive to sync with (default: auto-detect)\n");
    printf("  --delete         Delete extra files on device\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s ./local_dir /sf_dir\n", program_name);
    printf("  %s -v ./local_dir /sf_dir\n", program_name);
    printf("  %s -P secret ./local_dir /sf_dir\n", program_name);
    printf("  %s --delete ./local_dir /sf_dir\n", program_name);
    printf("  %s -b /dev/sdb1 ./local_dir /sf_dir\n", program_name);
}

int main(int argc, char* argv[]) {
    char drive[32] = {0};
    char* local_dir = NULL;
    char* dest_dir = NULL;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Parse command line options
    int opt;
    int long_index = 0;
    struct option long_options[] = {
        {"delete", no_argument, 0, 0},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "P:p:b:hvq", long_options, &long_index)) != -1) {
        switch (opt) {
            case 0:
                if (strcmp(long_options[long_index].name, "delete") == 0) {
                    delete_extras = 1;
                }
                break;
            case 'P':
                use_password = 1;
                strncpy(password, optarg, sizeof(password) - 1);
                password[sizeof(password) - 1] = '\0';
                break;
            case 'p':
                partition_number = atoi(optarg);
                use_specific_partition = 1;
                break;
            case 'b':
                use_specific_drive = 1;
                strncpy(drive_name, optarg, sizeof(drive_name) - 1);
                drive_name[sizeof(drive_name) - 1] = '\0';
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
    
    // Check minimum arguments (local directory, destination directory)
    if (argc - optind < 2) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Get arguments
    local_dir = argv[optind];
    dest_dir = argv[optind + 1];
    
    logmesg("Starting sf-rsync utility");
    logmesg_fmt("Local directory: %s\n", local_dir);
    logmesg_fmt("Destination directory: %s\n", dest_dir);
    
    // Check if local directory exists
    struct stat statbuf;
    if (stat(local_dir, &statbuf) != 0) {
        logmesg_fmt("Error: Cannot access local directory %s: %s\n", local_dir, strerror(errno));
        return 1;
    }
    
    if (!S_ISDIR(statbuf.st_mode)) {
        logmesg_fmt("Error: %s is not a directory\n", local_dir);
        return 1;
    }
    
    // Determine which drive to use
    if (use_specific_drive) {
        strncpy(drive, drive_name, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s\n", drive);
    } else {
        // Get the first available drive
        logmesg("No specific drive specified, finding first available drive");
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            return 1;
        }
        printf("Using first available drive: %s\n", drive);
    }
    
    // Check device availability
    int count = SFDiskGetCount();
    logmesg_fmt("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return 1;
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        logmesg("Failed to open drive");
        return 1;
    }
    
    logmesg_fmt("Starting synchronization from %s to %s\n", local_dir, dest_dir);
    
    // Synchronize directories
    int result = sync_directory_recursive(local_dir, dest_dir);
    
    if (result == 0) {
        logmesg("Synchronization completed successfully");
    } else {
        logmesg("Synchronization completed with errors");
    }
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    
    return result == 0 ? 0 : 1;
}
