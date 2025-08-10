#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sf-base.h"
#include "logging.h"

#define MAX_DRIVES 32

// use globals from sf-base

// Function prototypes
// No need for helper; base handles defaults and connection
void set_password_value(const char *pwd);
void set_drive_name(const char *drive);
void set_partition_number(int num);
const char* get_password();
int get_use_password();
const char* get_drive_name();
int get_use_specific_drive();
int get_partition_number();
int get_use_specific_partition();
void read_default_password();

// Function to show help
void show_help(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Format an SF storage device partition\n\n");
    printf("Options:\n");
    printf("  -P <password>    Password for the device\n");
    printf("  -p <partition>   Partition number (default: 0)\n");
    printf("  -b <drive>       Drive to format (default: auto-detect)\n");
    printf("  -v               Verbose output\n");
    printf("  -q               Quiet output\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s              # Format first available drive\n", program_name);
    printf("  %s -b /dev/sdb1 # Format specific drive\n", program_name);
    printf("  %s -P secret    # Format with password\n", program_name);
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

void set_password_value(const char *pwd) { setPassword(pwd); }

void set_drive_name(const char *drive) { setDrive(drive); }

void set_partition_number(int num) { setPartition(num); }

const char* get_password() { return getCurrentPassword(); }

int get_use_password() {
    return use_password;
}

const char* get_drive_name() { return getCurrentDrive(); }

int get_use_specific_drive() {
    return use_specific_drive;
}

int get_partition_number() { return getCurrentPartition(); }

int get_use_specific_partition() {
    return use_specific_partition;
}

// Try to read password from $HOME/.sfpass
void read_default_password() { if (loadDefaultPassword()) {} }

// Use SFStart/SFStop from base for connection and defaults

int main(int argc, char* argv[]) {
    int opt;
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:hvq")) != -1) {
        switch (opt) {
            case 'P':
                set_password_value(optarg);
                break;
            case 'p':
                set_partition_number(atoi(optarg));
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
        read_default_password();
        logmesg_fmt("No password specified, checking for default password \"%s\"", password);
    }
    
    // Determine drive; base will auto-select if not specified
    char drive[MAX_DRIVES] = {0};
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        if (!loadDefaultDrive()) {
            fprintf(stderr, "Failed to find available drive\n");
            return 1;
        }
        strncpy(drive, getCurrentDrive(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    }

    int64_t capacity = 0;
    int n = SFDiskGetCapacity(drive, &capacity);
    printf("capacity/%d: %ld\n", n, capacity);

    char szSerial[256];
    n = SFDiskGetSN(drive, szSerial, sizeof(szSerial));
    printf("sn/%d: %s\n", n, szSerial);
    
    uint32_t busNum = 0, devAddr = 0;
    n = SFDiskGetConnectionAddress(drive, &busNum, &devAddr);
    printf("connection/%d: %d,%d\n", n, busNum, devAddr);
    
    struct TFSLUNInfoList infoList;
    n = SFDiskGetLUNInfoList(drive, &infoList);
    if (n == 0) {
        struct TFSLUNInfo *info;
        int len = sizeof(infoList.m_List) / sizeof(*info);
        for (int i = 0; i < len; i++) {
            info = infoList.m_List + i;
            if(info->m_Size == 0)
                continue;
            printf("LUN[%d]: \n", i);
            printf("    DevLUN = %d\n", info->m_DevLUN);
            printf("    SysLUN = %d\n", info->m_SysLUN);
            printf("    Size = %ld\n", info->m_Size);
            printf("    Path = %c%c%c%c\n", info->m_Path[0], info->m_Path[1], info->m_Path[2], info->m_Path[3]);
            printf("    PermReadOnly = %d\n", info->m_PermReadOnly);
            printf("    TempReadOnly = %d\n", info->m_TempReadOnly);
            printf("    Type = %d\n", info->m_Type);
            printf("    BuiltInSize = %ld\n", info->m_BuiltInSize);
        }
    }

    // Open the drive
    setDrive(drive);
    if (!SFStart()) {
        fprintf(stderr, "Failed to open drive\n");
        return 1;
    }
    
    // Format the drive
    char root_dir[MAX_PATH];
    snprintf(root_dir, sizeof(root_dir), "%d:", partition_number);
    
    printf("Formatting %s...\n", root_dir);
    int result = SFFormatLocal(root_dir);
    if (result != 0) {
        fprintf(stderr, "Failed to format drive (error code: %d, %s)\n", result, getErrorName(result));
        SFDiskClose();
        return 1;
    }
    
    logmesg("Format operation completed successfully");
    
    // Set password if requested
    if (get_use_password()) {
        if (set_drive_password() != 0) {
            SFStop();
            return 1;
        }
    }
    
    // Close the drive
    SFStop();
    logmesg("Closed drive connection");
    printf("Format operation completed successfully\n");
    
    return 0;
}