#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>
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
static char password[256] = {0};          // Password for device access
static int use_password = 0;              // Flag indicating if password should be used
static int recursive = 0;                 // -R option for recursive copy
static char drive_name[256] = {0};        // Specific drive name if provided
static int use_specific_drive = 0;        // Flag indicating if specific drive was specified
static int partition_number = 0;          // Partition number (default: 0)
static int use_specific_partition = 0;    // Flag indicating if specific partition was specified

// External variables for partition support
extern int partition_number;
extern int use_specific_partition;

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
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    return 0;
}

// Function to open a drive with optional password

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
        printf("Error: Cannot open source file %s on SF storage (error code: %d, %s)\n", src_path, src_fd, getErrorName(src_fd));
        return -1;
    }
    
    // Create destination file
    logmesg_fmt("Creating destination file: %s\n", dest_path);
    dest_file = fopen(dest_path, "wb");
    if (!dest_file) {
        printf("Error: Cannot create destination file %s: %s\n", dest_path, strerror(errno));
        SFClose(src_fd);
        return -1;
    }
    
    // Copy data
    while ((bytes_read = SFRead(src_fd, buffer, BUFFER_SIZE)) > 0) {
        logmesg_fmt("Writing %u bytes to destination file\n", bytes_read);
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
        logmesg_fmt("Successfully copied %s to %s\n", src_path, dest_path);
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
    
    logmesg_fmt("Copying directory %s to %s\n", src_dir, dest_dir);
    
    // Extract partition number if present in source path (format: "partition:path")
    int partition = 0;
    const char* path_start = src_dir;
    
    if (sscanf(src_dir, "%d:%n", &partition, (int*)&path_start) < 1) {
        path_start = src_dir; // No partition specified
    }
    
    logmesg_fmt("Using partition: %d\n", partition);
    
    // Set separators for the file list format
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Get the file list
    logmesg_fmt("Getting file list for directory: %s\n", path_start);
    int result = SFGetFileList(src_dir, file_list, BUFFER_SIZE - 1);
    if (result <= 0) {
        printf("Error accessing directory: %s (error code: %d, %s)\n", src_dir, result, getErrorName(result));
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
                
                // Move to end of string
                current_pos = NULL;
            }
            
            // Build full paths
            if (partition > 0) {
                // Use partitioned path format for subdirectories and files
                snprintf(src_path, sizeof(src_path), "%d:%s/%s", partition, path_start, name);
            } else {
                snprintf(src_path, sizeof(src_path), "%s/%s", path_start, name);
            }
            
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
    return 0;
}

// Function to export files
int export_files(char* source_files[], int source_count, const char* local_dir) {
    int i;
    int result = 0;
    
    logmesg_fmt("Exporting %d files to %s\n", source_count, local_dir);
    
    // Create local destination directory
    if (create_local_directory(local_dir) != 0) {
        return -1;
    }
    
    for (i = 0; i < source_count; i++) {
        char* src_path = source_files[i];
        char dest_path[MAX_PATH];
        unsigned int attr;
        
        // Prepend partition number to source path
        char partitioned_src_path[MAX_PATH];
        snprintf(partitioned_src_path, sizeof(partitioned_src_path), "%d:%s", partition_number, src_path);
        logmesg_fmt("Using partitioned source path: %s\n", partitioned_src_path);
        
        // Get file attributes
        attr = SFGetAttrEx(partitioned_src_path);
        
        // Check if file exists
        if (attr == (unsigned int)-1) {
            printf("Error: Cannot access source %s: No such file or directory\n", partitioned_src_path);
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
        logmesg_fmt("Destination path: %s\n", dest_path);
        
        // Check if it's a directory
        int is_dir = (attr & FILE_ATTR_DIR) == FILE_ATTR_DIR;
        logmesg_fmt("Source %s is %s\n", partitioned_src_path, is_dir ? "a directory" : "a file");
        
        if (is_dir) {
            // Source is a directory
            if (recursive) {
                logmesg_fmt("Processing directory: %s\n", partitioned_src_path);
                copy_directory_recursive(partitioned_src_path, dest_path);
            } else {
                printf("Error: %s is a directory. Use -R option for recursive copy.\n", partitioned_src_path);
                result = -1;
            }
        } else {
            // Source is a regular file
            logmesg_fmt("Processing file: %s\n", partitioned_src_path);
            copy_file_from_sf(partitioned_src_path, dest_path);
        }
    }
    
    return result;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [-R] [-P password] [-p partition] <drive> <files>... <localdir>\n", program_name);
    printf("\nOptions:\n");
    printf("  -R               Recursive copy (create subdirs and preserve directory structure)\n");
    printf("  -P <password>    Password to access the device\n");
    printf("  -p <partition>   Partition number (default: 0)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s /dev/sdb1 file1.txt file2.txt ./local_dir\n", program_name);
    printf("  %s -R /dev/sdb1 folder1 ./local_backup\n", program_name);
    printf("  %s -P secret /dev/sdb1 file.txt ./secure\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[MAX_DRIVES] = {0};
    char* local_dir = NULL;
    int source_start = -1;
    int source_count = 0;
    int i;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Read default password from $HOME/.sfpass if it exists
    read_default_password();
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "RP:p:b:hvq")) != -1) {
        switch (opt) {
            case 'R':
                recursive = 1;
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
    
    logmesg("Starting sf-pull utility");
    
    // Check minimum arguments (at least one source, local directory)
    if (argc - optind < 2) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Find local directory (last argument)
    local_dir = argv[argc - 1];
    logmesg_fmt("Local directory: %s\n", local_dir);
    
    // Calculate source files
    source_start = optind;
    source_count = argc - optind - 1; // All args except the last one (local directory)
    
    if (source_count <= 0) {
        printf("Error: No source files specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    logmesg_fmt("Number of source files: %d\n", source_count);
    
    // Determine which drive to use
    if (use_specific_drive) {
        strncpy(drive, drive_name, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s", drive);
    } else {
        // Get the first available drive
        logmesg("No specific drive specified, finding first available drive");
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            fprintf(stderr, "Failed to find available drive\n");
            return 1;
        }
        logmesg_fmt("Using first available drive: %s\n", drive);
    }
    
    // Check device availability
    if (check_device_availability() != 0) {
        logmesg("No available devices");
        return 1;
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        logmesg("Failed to open drive");
        return 1;
    }
    
    // Export files
    char** source_files = &argv[source_start];
    int result = export_files(source_files, source_count, local_dir);
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    
    return result == 0 ? 0 : 1;
}
