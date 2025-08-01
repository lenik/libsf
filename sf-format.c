#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sf-api.h"
#include "sf-utils.h"

// Function to show help
void show_help(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Format an SF storage device\n\n");
    printf("Options:\n");
    printf("  -p <password>    Password for the device\n");
    printf("  -b <drive>       Drive to format (default: auto-detect)\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s              # Format first available drive\n", program_name);
    printf("  %s -b /dev/sdb1 # Format specific drive\n", program_name);
    printf("  %s -p secret    # Format with password\n", program_name);
}

// Function to set drive password
int set_drive_password() {
    return SFDiskSetPassword(get_password());
}

int main(int argc, char* argv[]) {
    int opt;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:h")) != -1) {
        switch (opt) {
            case 'p':
                set_password_value(optarg);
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
    
    // Get drive to use
    char drive[MAX_DRIVES] = {0};
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            return 1;
        }
    }
    
    printf("Formatting drive: %s\n", drive);
    
    // Open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Format the drive
    char root_dir[MAX_PATH];
    snprintf(root_dir, sizeof(root_dir), "%s:\\", drive);
    
    printf("Formatting %s...\n", root_dir);
    int result = SFFormat(root_dir);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive (error code: %d)\n", result);
        SFDiskClose();
        return 1;
    }
    
    // Set password if requested
    if (get_use_password() && set_drive_password() != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Close the drive
    SFDiskClose();
    printf("Format operation completed successfully\n");
    
    return 0;
}
