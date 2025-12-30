#include "sf-cmd.h"
#include "sf-api.h"
#include "sf-base.h"
#include "cdrom.h"
#include <stdio.h>
#include <string.h>

static void print_cdrom_info(const cdrom_info* info) {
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
}

int cmd_cdinfo(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
#ifdef __linux__
    // Get current drive
    const char* drive = NULL;
    if (use_specific_drive && strlen(drive_name) > 0) {
        drive = drive_name;
    } else {
        // Try to get current drive
        drive = sfx_getCurrentDrive();
        if (!drive || strlen(drive) == 0) {
            // Try to load default drive
            if (sfx_loadDefaultDrive()) {
                drive = sfx_getCurrentDrive();
            }
        }
    }
    
    if (!drive || strlen(drive) == 0) {
        logerror_fmt("cdinfo: no drive available");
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
    
    // Print device information
    print_cdrom_info(&info);
    
    return 0;
#else
    logerror_fmt("cdinfo: CDROM device information is only available on Linux");
    return -1;
#endif
}

const CommandDescriptor cmd_cdinfo_desc = {
    .name = "cdinfo",
    .aliases = NULL,
    .min_prefix_len = 4,
    .description = "Display CDROM device information",
    .usage = "cdinfo",
    .help_text = "Displays system device information for the CDROM partition\n"
                 "by matching the device serial number.\n"
                 "  Example: cdinfo",
    .execute = cmd_cdinfo
};

