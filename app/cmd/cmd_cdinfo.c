#include "../sf-cmd.h"
#include "sf-api.h"
#include "sf-base.h"
#include "cdrom.h"
#include <stdio.h>
#include <string.h>

static void print_cdrom_info(const cdrom_info* info, const cdrom_usage* usage) {
    printf("CDROM Device Information\n");
    printf("========================\n\n");
    
    printf("Device Name:      %s\n", info->device_name);
    printf("Device Path:      %s\n", info->device_path);
    if (strlen(info->cdrom_path) > 0) {
        printf("CDROM Symlink:    %s\n", info->cdrom_path);
    }
    printf("\n");
    
    if (strlen(info->vendor) > 0) {
        printf("Vendor:           %s\n", info->vendor);
    }
    if (strlen(info->model) > 0) {
        printf("Model:            %s\n", info->model);
    }
    if (strlen(info->version) > 0) {
        printf("Version:          %s\n", info->version);
    }
    if (strlen(info->serial) > 0) {
        printf("Serial Number:    %s\n", info->serial);
    }
    if (strlen(info->scsi_host) > 0) {
        printf("SCSI Host:        %s\n", info->scsi_host);
    }
    
    if (usage) {
        printf("\n");
        printf("CDROM Usage Information\n");
        printf("=======================\n\n");
        
        if (usage->capacity > 0) {
            printf("Capacity:         %lld bytes (%.2f MB, %.2f GB)\n", 
                   (long long)usage->capacity,
                   (double)usage->capacity / (1024.0 * 1024.0),
                   (double)usage->capacity / (1024.0 * 1024.0 * 1024.0));
        } else {
            printf("Capacity:         (unknown)\n");
        }
        
        if (usage->iso_size > 0) {
            printf("ISO Size:         %lld bytes (%.2f MB, %.2f GB)\n", 
                   (long long)usage->iso_size,
                   (double)usage->iso_size / (1024.0 * 1024.0),
                   (double)usage->iso_size / (1024.0 * 1024.0 * 1024.0));
        } else {
            printf("ISO Size:         (unknown)\n");
        }
        
        if (usage->used_size > 0) {
            printf("Used Size:        %lld bytes (%.2f MB, %.2f GB)\n", 
                   (long long)usage->used_size,
                   (double)usage->used_size / (1024.0 * 1024.0),
                   (double)usage->used_size / (1024.0 * 1024.0 * 1024.0));
            if (usage->capacity > 0) {
                int percent = (int)((usage->used_size * 100) / usage->capacity);
                printf("Usage:            %d%%\n", percent);
            }
        } else {
            printf("Used Size:        (unknown)\n");
        }
    }
}

int cmd_cdinfo(int argc, char** argv) {
    drive_config *config = require_config();
#ifdef __linux__
    // Save current drive state
    const char* current_drive = config->drive;
    char saved_drive[256] = {0};
    int was_drive_open = 0;
    
    if (current_drive) {
        strncpy(saved_drive, current_drive, sizeof(saved_drive) - 1);
        saved_drive[sizeof(saved_drive) - 1] = '\0';
        was_drive_open = 1;
    }
    
    // Close current drive if open
    if (was_drive_open) {
        SFDiskClose();
    }
    
    // Get drive to use
    const char* drive = NULL;
    char drive_buf[4] = {0};
    
    if (argc > 1 && argv[1] != NULL && strlen(argv[1]) > 0) {
        // DRIVE argument specified
        drive_buf[0] = argv[1][0];
        drive_buf[1] = ':';
        drive_buf[2] = '\0';
        drive = drive_buf;
    } else {
        // Try to get current drive
        drive = config ? config->drive : NULL;
        if (!drive || strlen(drive) == 0) {
            // Try to load default drive
            if (config && drive_config_loadDefaultDrive(config)) {
                drive = config->drive;
            }
        }
    }
    
    if (!drive || strlen(drive) == 0) {
        logerror_fmt("cdinfo: no drive available");
        // Restore original drive state
        SFDiskClose();
        if (was_drive_open && saved_drive[0] != '\0' && config) {
            drive_config_drive(config, saved_drive);
            const char* restore_pwd = config ? config->password : NULL;
            if (!restore_pwd || strlen(restore_pwd) == 0) {
                restore_pwd = "123456";
            }
            SFDiskOpen(saved_drive, restore_pwd);
        }
        return -1;
    }
    
    // Get serial number
    char szSerial[256] = {0};
    int ret = SFDiskGetSN(drive, szSerial, sizeof(szSerial) - 1);
    
    // SFDiskGetSN returns the length of the serial number string on success
    if (ret <= 0) {
        logerror_fmt("cdinfo: failed to get serial number (error code: %d, %s)", ret, getErrorName(ret));
        return -1;
    }
    
    // Ensure null termination
    if (ret >= (int)sizeof(szSerial)) {
        szSerial[sizeof(szSerial) - 1] = '\0';
    } else {
        szSerial[ret] = '\0';
    }
    
    loginfo_fmt("cdinfo: retrieved serial number: '%s' (length: %d)", szSerial, ret);
    
    // Find CDROM device by serial
    cdrom_info info;
    int find_result = find_cdrom_by_serial(szSerial, &info);
    logdebug_fmt("cdinfo: find_cdrom_by_serial returned: %d", find_result);
    
    if (find_result != 0) {
        logerror_fmt("cdinfo: no CDROM device found matching serial: %s", szSerial);
        logdebug_fmt("cdinfo: serial number length: %d, first 10 chars: '%.10s'", ret, szSerial);
        return -1;
    }
    
    // Get CDROM usage information (capacity, used_size, iso_size)
    cdrom_usage usage;
    int usage_result = get_cdrom_usage(&info, NULL, &usage);
    if (usage_result != 0) {
        logdebug_fmt("cdinfo: failed to get CDROM usage information");
        // Continue anyway, just won't show usage info
        memset(&usage, 0, sizeof(usage));
    }
    
    // Print device information
    print_cdrom_info(&info, &usage);
    
    // Restore original drive state
    SFDiskClose();
    if (was_drive_open && saved_drive[0] != '\0') {
        drive_config_drive(config, saved_drive);
        const char* restore_pwd = config->password;
        if (!restore_pwd || strlen(restore_pwd) == 0) {
            restore_pwd = "123456";
        }
        SFDiskOpen(saved_drive, restore_pwd);
    }
    
    return 0;
#else
    (void)argc;
    (void)argv;
    logerror_fmt("cdinfo: CDROM device information is only available on Linux");
    return -1;
#endif
}

const CommandDescriptor cmd_cdinfo_desc = {
    .name = "cdinfo",
    .aliases = NULL,
    .min_prefix_len = 4,
    .description = "Display CDROM device information",
    .usage = "cdinfo [DRIVE]",
    .help_text = "Displays system device information for the CDROM partition\n"
                 "by matching the device serial number.\n"
                 "If DRIVE is specified, show cdrom info of the specified drive.\n"
                 "  Example: cdinfo\n"
                 "  Example: cdinfo A",
    .execute = cmd_cdinfo
};

