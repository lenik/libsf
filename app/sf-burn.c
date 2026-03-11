#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <getopt.h>

#include "sf-base.h"
#include "sf-api.h"
#include <bas/log/uselog.h>

#define MAX_DRIVES 32

// Global config variable
static drive_config *config = NULL;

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
    
    // Initialize config first (before parsing options)
    config = sfx_init();
    if (!config) {
        fprintf(stderr, "Failed to initialize drive configuration\n");
        return 1;
    }
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:hvq")) != -1) {
        switch (opt) {
            case 'p':
                drive_config_password(config, optarg);
                break;
            case 'b':
                drive_config_drive(config, optarg);
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                show_help(argv[0]);
                free(config);
                return 0;
            default:
                show_help(argv[0]);
                free(config);
                return 1;
        }
    }
    
    logmesg("Starting sf-burn utility");
    
    // Get ISO file argument
    if (optind >= argc) {
        printf("Error: ISO file not specified\n");
        show_help(argv[0]);
        free(config);
        return 1;
    }
    
    strncpy(iso_file, argv[optind], sizeof(iso_file) - 1);
    iso_file[sizeof(iso_file) - 1] = '\0';
    
    logmesg_fmt("Using ISO file: %s\n", iso_file);
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!config->password_specified) {
        logmesg("No password specified, checking for default password");
        drive_config_loadDefaultPassword(config);
    }
    
    // Check device availability
    int count = SFDiskGetCount();
    logmesg_fmt("Available drives: %d\n", count);
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        free(config);
        return 1;
    }
    
    // Get drive name
    char drive[32];
    if (config->drive_specified) {
        strncpy(drive, config->drive, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s\n", drive);
    } else {
        logmesg("No specific drive specified, finding first available drive");
        if (!drive_config_loadDefaultDrive(config)) {
            fprintf(stderr, "Failed to find available drive\n");
            free(config);
            return 1;
        }
        strncpy(drive, config->drive, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    }
    
    // Open the drive
    if (!sfx_start(config)) {
        fprintf(stderr, "Failed to open drive\n");
        free(config);
        return 1;
    }
    
    // Burn ISO to CDROM
    if (burn_iso_to_cdrom(drive, iso_file) != 0) {
        sfx_stop(config);
        free(config);
        return 1;
    }
    
    // Close the drive
    sfx_stop(config);
    free(config);
    logmesg("Closed drive connection");
    printf("ISO burn operation completed successfully\n");
    
    return 0;
}