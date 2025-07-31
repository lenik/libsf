#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "sf-api.h"
#include "sf-utils.h"
#include "sf-utils.h"

// Function to set password on the drive
int set_drive_password() {
    if (!get_use_password()) {
        printf("No password specified to set\n");
        return -1;
    }
    
    printf("Setting password on the drive...\n");
    int result = SFDiskSetPassword(get_password());
    if (result != 0) {
        printf("Failed to set password (error code: %d)\n", result);
        return -1;
    }
    
    printf("Password successfully set\n");
    return 0;
}

// Function to format the drive
int format_drive(const char* root_dir) {
    printf("Formatting drive at %s...\n", root_dir);
    int result = SFFormat(root_dir);
    if (result != 0) {
        printf("Failed to format drive (error code: %d)\n", result);
        return -1;
    }
    
    printf("Drive successfully formatted\n");
    return 0;
}

void show_help(const char* prog_name) {
    printf("Usage: %s [options]\n", prog_name);
    printf("Options:\n");
    printf("  -p <password>    Specify password for the drive\n");
    printf("  -b <drive>       Specify drive to format\n");
    printf("  -h               Show this help message\n");
    printf("\n");
    printf("If -p is not specified, the program will try to read the password from $HOME/.sfpass\n");
    printf("If -b is not specified, the first available drive will be used\n");
}

int main(int argc, char* argv[]) {
    int opt;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:h")) != -1) {
        switch (opt) {
            case 'p':
                set_password_value(optarg);
                set_password_flag(1);
                break;
            case 'b':
                set_drive_name(optarg);
                break;
            case 'h':
                show_help(argv[0]);
                return 0;
            default:
                show_help(argv[0]);
                return 1;
        }
    }
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        read_default_password();
    }
    
    // Check device availability
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return 1;
    }
    
    // Get drive name
    char drive[MAX_PATH];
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
    
    // Format the drive
    char root_dir[MAX_PATH];
    snprintf(root_dir, sizeof(root_dir), "%s:\\", drive);
    
    if (format_drive(root_dir) != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Set password if requested
    if (get_password_flag() && set_drive_password() != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Close the drive
    SFDiskClose();
    printf("Format operation completed successfully\n");
    
    return 0;
}