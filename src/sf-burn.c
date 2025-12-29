#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <getopt.h>

#include "sf-base.h"
#include "logging.h"

#define MAX_DRIVES 32

// use globals from sf-base instead of duplicating

// Function to show help
void show_help(const char* program_name) {
    printf("Usage: %s [options] <iso_file>\n", program_name);
    printf("Burn an ISO file to an SF storage device\n\n");
    printf("Options:\n");
    printf("  -p <password>    Password for the device\n");
    printf("  -b <drive>       Drive to burn to (default: auto-detect)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s image.iso              # Burn ISO to first available drive\n", program_name);
    printf("  %s -b /dev/sdb1 image.iso # Burn ISO to specific drive\n", program_name);
    printf("  %s -p secret image.iso    # Burn ISO with password\n", program_name);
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
    // Delegate to base helpers
    if (!sfx_loadDefaultDrive()) return -1;
    strncpy(drive, sfx_getCurrentDrive(), drive_size - 1);
    drive[drive_size - 1] = '\0';
    return 0;
}

int open_drive(const char* drive) {
    sfx_setDrive(drive);
    return sfx_start() ? 0 : -1;
}

// Callback function for burning progress
void burn_callback(size_t nCustomData, size_t nPos, size_t nMax) {
    double percent = (double) nPos / (double) nMax * 100.0;
    printf("Burning progress: %.1f (%ld / %ld)        \r", //
        percent, nPos, nMax);
}

// Function to burn ISO to CDROM
int burn_iso_to_cdrom(const char* drive, const char* iso_file) {
    logmesg_fmt("Burning ISO %s to drive %s\n", iso_file, drive);
    printf("Burning ISO %s to drive %s...\n", iso_file, drive);
    
    struct stat st;
    if (stat(iso_file, &st) != 0) {
        fprintf(stderr, "Cannot access ISO file: %s\n", iso_file);
        return -1;
    }
    
    int result = SFDiskUpdateCDROM(drive, iso_file, (void*)burn_callback, 0);
    if (result != 0) {
        fprintf(stderr, "Failed to burn ISO (error code: %d)\n", result);
        return -1;
    }
    
    logmesg("ISO burn completed successfully");
    return 0;
}

int main(int argc, char* argv[]) {
    int opt;
    char iso_file[256] = {0};
    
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
    
    logmesg("Starting sf-burn utility");
    
    // Get ISO file argument
    if (optind >= argc) {
        printf("Error: ISO file not specified\n");
        show_help(argv[0]);
        return 1;
    }
    
    strncpy(iso_file, argv[optind], sizeof(iso_file) - 1);
    iso_file[sizeof(iso_file) - 1] = '\0';
    
    logmesg_fmt("Using ISO file: %s\n", iso_file);
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    // Check device availability
    int count = SFDiskGetCount();
    logmesg_fmt("Available drives: %d\n", count);
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return 1;
    }
    
    // Get drive name
    char drive[32];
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
    
    // Open the drive
    if (open_drive(drive) != 0) {
        fprintf(stderr, "Failed to open drive\n");
        return 1;
    }
    
    // Burn ISO to CDROM
    if (burn_iso_to_cdrom(drive, iso_file) != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Close the drive
    sfx_stop();
    logmesg("Closed drive connection");
    printf("ISO burn operation completed successfully\n");
    
    return 0;
}