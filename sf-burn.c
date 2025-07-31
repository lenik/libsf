#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "sf-api.h"
#include "sf-utils.h"

// Callback function for burning progress
void burn_callback(int progress, size_t custom_data) {
    printf("Burning progress: %d%%\n", progress);
}

// Function to burn ISO to CDROM
int burn_iso_to_cdrom(const char* drive, const char* iso_file) {
    printf("Burning ISO %s to drive %s...\n", iso_file, drive);
    
    struct stat st;
    if (stat(iso_file, &st) != 0) {
        printf("ISO file %s does not exist\n", iso_file);
        return -1;
    }
    
    int result = SFDiskUpdateCDROM(drive, iso_file, (void*)burn_callback, 0);
    if (result != 0) {
        printf("Failed to burn ISO to CDROM (error code: %d)\n", result);
        return -1;
    }
    
    printf("ISO successfully burned to CDROM\n");
    return 0;
}

void show_help(const char* prog_name) {
    printf("Usage: %s [options] <iso_file>\n", prog_name);
    printf("Options:\n");
    printf("  -p <password>    Specify password for the drive\n");
    printf("  -b <drive>       Specify drive to burn ISO to\n");
    printf("  -h               Show this help message\n");
    printf("\n");
    printf("If -p is not specified, the program will try to read the password from $HOME/.sfpass\n");
    printf("If -b is not specified, the first available drive will be used\n");
}

int main(int argc, char* argv[]) {
    int opt;
    char iso_file[MAX_PATH] = {0};
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:h")) != -1) {
        switch (opt) {
            case 'p':
                strncpy(password, optarg, sizeof(password) - 1);
                password[sizeof(password) - 1] = '\0';
                use_password = 1;
                break;
            case 'b':
                strncpy(drive_name, optarg, sizeof(drive_name) - 1);
                drive_name[sizeof(drive_name) - 1] = '\0';
                use_specific_drive = 1;
                break;
            case 'h':
                show_help(argv[0]);
                return 0;
            default:
                show_help(argv[0]);
                return 1;
        }
    }
    
    // Get ISO file argument
    if (optind >= argc) {
        printf("Error: ISO file not specified\n");
        show_help(argv[0]);
        return 1;
    }
    
    strncpy(iso_file, argv[optind], sizeof(iso_file) - 1);
    iso_file[sizeof(iso_file) - 1] = '\0';
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!use_password) {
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
    if (use_specific_drive) {
        strncpy(drive, drive_name, sizeof(drive) - 1);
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
    
    // Burn ISO to CDROM
    if (burn_iso_to_cdrom(drive, iso_file) != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Close the drive
    SFDiskClose();
    printf("ISO burn operation completed successfully\n");
    
    return 0;
}