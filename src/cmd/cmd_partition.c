#include "sf-cmd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cmd_partition(const char* args) {
    if (args && strlen(args) > 0) {
        // Set partition - validate first
        int part = atoi(args);
        const char* drive = sfx_getCurrentDrive();
        
        // Check if partition is valid before switching
        if (drive && !sfx_isValidPartition(drive, part)) {
            fprintf(stderr, "Invalid partition: %d\n", part);
            return -1;
        }
        
        // Partition is valid, switch to it
        sfx_setPartition(part);
        partition_number = part;
        use_specific_partition = 1;
        
        // Update drive CWD with new partition
        DriveCwd* cwd = get_current_drive_cwd();
        if (cwd) {
            cwd->partition = part;
        }
        
        printf("Partition set to: %d\n", part);
    } else {
        // Get current partition
        printf("Current partition: %d\n", sfx_getCurrentPartition());
    }
    return 0;
}

static const char* partition_aliases[] = { "p", NULL };

const CommandDescriptor cmd_partition_desc = {
    .name = "partition",
    .aliases = partition_aliases,
    .min_prefix_len = 2,
    .description = "Get or set current partition",
    .usage = "partition [number]",
    .help_text = "Gets or sets the current partition number.\n  Example: partition 1 (sets partition to 1)\n           partition (shows current partition)",
    .execute = cmd_partition
};

