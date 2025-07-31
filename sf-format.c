#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "sf-api.h"
#include "sf-utils.h"

// External function declarations
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();
extern int SFDiskSetPassword(const char * szNewPwd);
extern int SFFormat(const char * szRootDir);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#define MAX_DRIVES 256
#define MAX_PATH 512

// Global variables for options
char password[256] = {0};
int use_password = 0;
char drive_name[256] = {0};
int use_specific_drive = 0;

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

// Function to read default password from $HOME/.sfpass
void read_default_password() {
    char* home_dir = getenv("HOME");
    if (!home_dir) {
        return;
    }
    
    char sfpass_path[MAX_PATH];
    snprintf(sfpass_path, sizeof(sfpass_path), "%s/.sfpass", home_dir);
    
    FILE* fp = fopen(sfpass_path, "r");
    if (!fp) {
        return;
    }
    
    if (fgets(password, sizeof(password), fp)) {
        // Remove trailing newline if present
        char* newline = strchr(password, '\n');
        if (newline) {
            *newline = '\0';
        }
        use_password = 1;
    }
    
    fclose(fp);
}

// Function to open a drive with optional password
int open_drive(const char* drive) {
    int result;
    
    if (use_password) {
        printf("Opening drive %s with password...\n", drive);
        result = SFDiskOpen(drive, password);
    } else {
        printf("Opening drive %s without password...\n", drive);
        result = SFDiskOpen(drive, NULL);
    }
    
    if (result != 0) {
        printf("Failed to open drive %s (error code: %d)\n", drive, result);
        return -1;
    }
    
    printf("Successfully opened drive %s\n", drive);
    return 0;
}

// Function to set password on the drive
int set_drive_password() {
    if (!use_password) {
        printf("No password specified to set\n");
        return -1;
    }
    
    printf("Setting password on the drive...\n");
    int result = SFDiskSetPassword(password);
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
                strncpy(password, optarg, sizeof(password) - 1);
                password[sizeof(password) - 1] = '\0';
                use_password = 1;
                set_password = 1;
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
    
    // Format the drive
    char root_dir[MAX_PATH];
    snprintf(root_dir, sizeof(root_dir), "%s:\\", drive);
    
    if (format_drive(root_dir) != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Set password if requested
    if (set_password && set_drive_password() != 0) {
        SFDiskClose();
        return 1;
    }
    
    // Close the drive
    SFDiskClose();
    printf("Format operation completed successfully\n");
    
    return 0;
}