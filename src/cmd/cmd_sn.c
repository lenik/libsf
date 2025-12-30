#include "sf-cmd.h"
#include "sf-api.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>

int cmd_sn(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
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
        logerror_fmt("sn: no drive available");
        return -1;
    }
    
    // Get serial number
    char szSerial[256] = {0};
    int ret = SFDiskGetSN(drive, szSerial, sizeof(szSerial) - 1);
    
    // SFDiskGetSN returns the length of the serial number string on success
    if (ret <= 0) {
        logerror_fmt("sn: failed to get serial number (error code: %d, %s)", ret, getErrorName(ret));
        return -1;
    }
    
    // Ensure null termination (the function should have done this, but be safe)
    if (ret >= (int)sizeof(szSerial)) {
        szSerial[sizeof(szSerial) - 1] = '\0';
    } else {
        szSerial[ret] = '\0';
    }
    
    // Print serial number
    printf("%s\n", szSerial);
    
    return 0;
}

const CommandDescriptor cmd_sn_desc = {
    .name = "sn",
    .aliases = NULL,
    .min_prefix_len = 2,
    .description = "Print serial number",
    .usage = "sn",
    .help_text = "Prints the serial number of the current drive.\n  Example: sn",
    .execute = cmd_sn
};
