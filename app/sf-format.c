#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sf-base.h"
#include "sf-api.h"
#include <bas/log/uselog.h>

#define MAX_DRIVES 32

// Global config variable
static drive_config *config = NULL;

// Function prototypes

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
int set_drive_password(void) {
    logmesg("Setting drive password");
    int result = SFDiskSetPassword(config->password);
    if (result != 0) {
        logmesg_fmt("Failed to set drive password (error code: %d)\n", result);
        return -1;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    int opt;
    
    // Initialize config first (before parsing options)
    config = sfx_init();
    if (!config) {
        fprintf(stderr, "Failed to initialize drive configuration\n");
        return 1;
    }
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "P:p:b:hvq")) != -1) {
        switch (opt) {
            case 'P':
                drive_config_password(config, optarg);
                break;
            case 'p':
                drive_config_partition(config, atoi(optarg));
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
    
    logmesg("Starting sf-format utility");
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!config->password_specified) {
        if (drive_config_loadDefaultPassword(config)) {
            logmesg_fmt("No password specified, using default password");
        }
    }
    
    // Determine drive; base will auto-select if not specified
    char drive[MAX_DRIVES] = {0};
    if (config->drive_specified) {
        strncpy(drive, config->drive, sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        if (!drive_config_loadDefaultDrive(config)) {
            fprintf(stderr, "Failed to find available drive\n");
            free(config);
            return 1;
        }
        strncpy(drive, config->drive, sizeof(drive) - 1);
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
    if (!sfx_start(config)) {
        fprintf(stderr, "Failed to open drive\n");
        free(config);
        return 1;
    }
    
    int result = sfx_format(config, "");
    if (result != 0) {
        const char *name = getErrorName(result);
        if (name == 0) name = "?";
        fprintf(stderr, "Failed to format drive (error code: %d, %s)\n", result, name);
        sfx_stop(config);
        free(config);
        return 1;
    }
    
    logmesg("Format operation completed successfully");
    
    // Set password if requested
    if (config->password_specified) {
        if (set_drive_password() != 0) {
            sfx_stop(config);
            free(config);
            return 1;
        }
    }
    
    // Close the drive
    sfx_stop(config);
    free(config);
    logmesg("Closed drive connection");
    printf("Format operation completed successfully\n");
    
    return 0;
}
