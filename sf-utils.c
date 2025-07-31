#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "sf-api.h"

#define MAX_DRIVES 256
#define MAX_PATH 512

// Common global variables (static to this file)
static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
static int set_password = 0;

// Getter and setter functions
void set_password_flag(int value) {
    set_password = value;
}

int get_password_flag() {
    return set_password;
}

void set_password_value(const char* passwd) {
    if (passwd) {
        strncpy(password, passwd, sizeof(password) - 1);
        password[sizeof(password) - 1] = '\0';
    } else {
        password[0] = '\0';
    }
    use_password = 1;
}

void set_drive_name(const char* drive) {
    if (drive) {
        strncpy(drive_name, drive, sizeof(drive_name) - 1);
        drive_name[sizeof(drive_name) - 1] = '\0';
    } else {
        drive_name[0] = '\0';
    }
    use_specific_drive = 1;
}

void set_use_specific_drive(int value) {
    use_specific_drive = value;
}

int get_use_specific_drive() {
    return use_specific_drive;
}

char* get_password() {
    return password;
}

int get_use_password() {
    return use_password;
}

char* get_drive_name() {
    return drive_name;
}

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