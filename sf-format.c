#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sf-api.h"
#include "logging.h"

#define MAX_DRIVES 32

static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;

// Function prototypes
int get_first_drive(char* drive, size_t drive_size);
int open_drive(const char* drive);
void set_password_value(const char *pwd);
void set_drive_name(const char *drive);
const char* get_password();
int get_use_password();
const char* get_drive_name();
int get_use_specific_drive();
void read_default_password();

// Function to show help
void show_help(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Format an SF storage device\n\n");
    printf("Options:\n");
    printf("  -p <password>    Password for the device\n");
    printf("  -b <drive>       Drive to format (default: auto-detect)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s              # Format first available drive\n", program_name);
    printf("  %s -b /dev/sdb1 # Format specific drive\n", program_name);
    printf("  %s -p secret    # Format with password\n", program_name);
}

// Function to set drive password
int set_drive_password() {
    logmesg("Setting drive password");
    int result = SFDiskSetPassword(get_password());
    if (result != 0) {
        logmesg_fmt("Failed to set drive password (error code: %d)\n", result);
        return -1;
    }
    return 0;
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

int main(int argc, char* argv[]) {
    int opt;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:hvq")) != -1) {
        switch (opt) {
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
                show_help(argv[0]);
                return 0;
            default:
                show_help(argv[0]);
                return 1;
        }
    }
    
    logmesg("Starting sf-format utility");
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    // Get drive to use
    char drive[MAX_DRIVES] = {0};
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
    
    int n = SFDiskSetPassword("12345678");
    logmesg_fmt("Setting password: %d, %s\n", n, getErrorName(n));

    printf("Formatting drive: %s\n", drive);
    
    // // Open the drive
    // if (open_drive(drive) != 0) {
    //     fprintf(stderr, "Failed to open drive\n");
    //     return 1;
    // }
    
    // Format the drive
    char root_dir[MAX_PATH];
    snprintf(root_dir, sizeof(root_dir), "%s", drive);
    
    printf("Formatting %s...\n", root_dir);
    int result = SFFormat(root_dir);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive (error code: %d, %s)\n", result, getErrorName(result));
        SFDiskClose();
        return 1;
    }
    
    logmesg("Format operation completed successfully");
    
    // Set password if requested
    if (get_use_password()) {
        if (set_drive_password() != 0) {
            SFDiskClose();
            return 1;
        }
    }
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    printf("Format operation completed successfully\n");
    
    return 0;
}