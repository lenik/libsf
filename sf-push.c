#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>

#include "sf-api.h"
#include "logging.h"

#define BUFFER_SIZE 4096

// Global variables for options
static char password[256] = {0};
static int use_password = 0;
static int recursive = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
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

// Function to copy a single file
int copy_file(const char* src_path, const char* dest_path) {
    FILE* src_file = NULL;
    int dest_fd = -1;
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned int bytes_written;
    int result = 0;
    
    logmesg_fmt("Copying %s to %s\n", src_path, dest_path);
    logmesg_fmt("Copying %s to %s\n", src_path, dest_path);
    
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
        int n = SFClose(dest_fd);
        if (n != 0 && result == 0) {
            printf("Warning: Failed to close destination file %s (error code: %d, %s)\n", dest_path, n, getErrorName(n));
            result = -1;
        }
    }
    
    if (result == 0) {
        logmesg_fmt("Successfully copied %s to %s\n", src_path, dest_path);
    }
    
    return result;
}

// Function to create directory on SF storage
int create_directory(const char* dir_path) {
    logmesg_fmt("Creating directory: %s\n", dir_path);
    int result = SFNewDir(dir_path);
    if (result != 0) {
        printf("Warning: Failed to create directory %s (error code: %d, %s)\n", dir_path, result, getErrorName(result));
        return -1;
    }
    return 0;
}

// Function to copy directory recursively
int copy_directory_recursive(const char* src_dir, const char* dest_dir) {
    DIR* dir = NULL;
    struct dirent* entry;
    char src_path[MAX_PATH];
    char dest_path[MAX_PATH];
    
    logmesg_fmt("Copying directory %s to %s\n", src_dir, dest_dir);
    
    // Create destination directory
    create_directory(dest_dir);
    
    // Open source directory
    dir = opendir(src_dir);
    if (!dir) {
        printf("Error: Cannot open source directory %s: %s\n", src_dir, strerror(errno));
        return -1;
    }
    
    // Process each entry
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Build full paths
        snprintf(src_path, sizeof(src_path), "%s/%s", src_dir, entry->d_name);
        
        // Build partitioned destination path
        char partitioned_dest_path[MAX_PATH];
        snprintf(partitioned_dest_path, sizeof(partitioned_dest_path), "%d:%s/%s", partition_number, dest_dir, entry->d_name);
        
        // Handle files and directories
        struct stat statbuf;
        if (stat(src_path, &statbuf) != 0) {
            printf("Error: Cannot access source %s: %s\n", src_path, strerror(errno));
            closedir(dir);
            return -1;
        }
        
        if (S_ISDIR(statbuf.st_mode)) {
            // Recursive directory copy
            copy_directory_recursive(src_path, partitioned_dest_path);
        } else if (S_ISREG(statbuf.st_mode)) {
            // Regular file copy
            copy_file(src_path, partitioned_dest_path);
        }
    }
    
    closedir(dir);
    return 0;
}

// Function to copy files
int copy_files(char* source_files[], int source_count, const char* dest_dir) {
    int i;
    int result = 0;
    
    for (i = 0; i < source_count; i++) {
        char* src_path = source_files[i];
        char dest_path[MAX_PATH];
        struct stat statbuf;
        
        logmesg_fmt("Processing source file: %s\n", src_path);
        
        // Get file info
        if (stat(src_path, &statbuf) != 0) {
            printf("Error: Cannot access source %s: %s\n", src_path, strerror(errno));
            result = -1;
            continue;
        }
        
        // Build destination path with partition prefix
        char partitioned_dest_path[MAX_PATH];
        char* filename = basename(src_path);
        snprintf(partitioned_dest_path, sizeof(partitioned_dest_path), "%d:%s/%s", partition_number, dest_dir, filename);
        logmesg_fmt("Using partitioned destination path: %s\n", partitioned_dest_path);
        
        if (S_ISDIR(statbuf.st_mode)) {
            // Source is a directory
            if (recursive) {
                copy_directory_recursive(src_path, partitioned_dest_path);
            } else {
                printf("Error: %s is a directory. Use -R option for recursive copy.\n", src_path);
                result = -1;
            }
        } else if (S_ISREG(statbuf.st_mode)) {
            // Source is a regular file
            copy_file(src_path, partitioned_dest_path);
        } else {
            printf("Error: %s is not a regular file or directory\n", src_path);
            result = -1;
        }
    }
    
    return result;
}

// Function to check device availability
/*
int check_device_availability() {
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    return 0;
}
*/

void print_usage(const char* program_name) {
    printf("Usage: %s [-R] [-P password] [-p partition] [-b drive] <files>... <destination>\n", program_name);
    printf("\nOptions:\n");
    printf("  -R               Recursive copy (create subdirs and preserve directory structure)\n");
    printf("  -P <password>    Password to access the device\n");
    printf("  -p <partition>   Partition number (default: 0)\n");
    printf("  -b <drive>       Drive to use (default: first available)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s file.txt /destination\n", program_name);
    printf("  %s -R folder1 /destination\n", program_name);
    printf("  %s -P secret file.txt /secure\n", program_name);
    printf("  %s -b /dev/sdb1 file.txt /destination\n", program_name);
    printf("  %s -v file.txt /destination\n", program_name);
    printf("  %s -Rv folder1 /destination\n", program_name);
}

int main(int argc, char* argv[]) {
    int opt;
    char drive[32] = {0};
    char* dest_dir = NULL;
    int source_start = -1;
    int source_count = 0;
    int i;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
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
    
    // Check minimum arguments (at least one source, destination)
    if (argc - optind < 2) {
        printf("Error: Insufficient arguments\n");
        print_usage(argv[0]);
        return 1;
    }
    
    logmesg("Starting sf-push utility");
    
    // Find destination (last argument)
    dest_dir = argv[argc - 1];
    logmesg_fmt("Destination directory: %s\n", dest_dir);
    
    // Calculate source files
    source_start = optind;
    source_count = argc - optind - 1; // All args except the last one (destination)
    
    if (source_count <= 0) {
        printf("Error: No source files specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    logmesg_fmt("Number of source files: %d\n", source_count);
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!use_password) {
        logmesg("No password specified, checking for default password");
        read_default_password();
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
            fprintf(stderr, "Failed to find available drive\n");
            return 1;
        }
        logmesg_fmt("Using first available drive: %s\n", drive);
    }
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Copy files
    char** source_files = &argv[source_start];
    int result = copy_files(source_files, source_count, dest_dir);
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    
    return result == 0 ? 0 : 1;
}
