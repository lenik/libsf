#include "sf-cmd.h"
#include "sf-base.h"
#include "logging.h"
#include "sf-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cmd_get(int argc, char** argv) {
    if (argc < 2) {
        // List all system variables
        printf("System variables:\n");
        printf("  io_slowdown = %d (milliseconds to sleep between each block read/write)\n", 
               sfx_get_io_slowdown());
        printf("  loglevel = %d (logging verbosity level: 0=quiet, 1=normal, 2=info, 3=log, 4=debug)\n",
               get_loglevel());
        const char* drive = sfx_getCurrentDrive();
        printf("  drive = %s (current drive)\n", drive ? drive : "(none)");
        printf("  partition = %d (current partition)\n", sfx_getCurrentPartition());
        const char* pwd = sfx_getCurrentPassword();
        if (pwd && strlen(pwd) > 0) {
            printf("  password = (set, length: %ld)\n", strlen(pwd));
        } else {
            printf("  password = (not set)\n");
        }
        return 0;
    }
    
    // Get specific variable
    const char* var_name = argv[1];
    if (strcmp(var_name, "io_slowdown") == 0) {
        printf("%d\n", sfx_get_io_slowdown());
        return 0;
    } else if (strcmp(var_name, "loglevel") == 0) {
        printf("%d\n", get_loglevel());
        return 0;
    } else if (strcmp(var_name, "drive") == 0) {
        const char* drive = sfx_getCurrentDrive();
        printf("%s\n", drive ? drive : "");
        return 0;
    } else if (strcmp(var_name, "partition") == 0) {
        printf("%d\n", sfx_getCurrentPartition());
        return 0;
    } else if (strcmp(var_name, "password") == 0) {
        const char* pwd = sfx_getCurrentPassword();
        if (pwd && strlen(pwd) > 0) {
            printf("(set, length: %ld)\n", strlen(pwd));
        } else {
            printf("(not set)\n");
        }
        return 0;
    } else {
        logerror_fmt("Unknown system variable: %s", var_name);
        return -1;
    }
}

int cmd_set(int argc, char** argv) {
    if (argc < 2) {
        logerror_fmt("Usage: set <variable>=<value>");
        return -1;
    }
    
    // Make a copy of the argument since we need to modify it
    char* args_copy = strdup(argv[1]);
    if (!args_copy) {
        logerror_fmt("Out of memory");
        return -1;
    }
    
    // Parse variable=value
    char* equals = strchr(args_copy, '=');
    if (!equals) {
        logerror_fmt("Invalid format. Use: set <variable>=<value>");
        free(args_copy);
        return -1;
    }
    
    *equals = '\0';
    char* var_name = args_copy;
    char* var_value = equals + 1;
    
    // Trim whitespace
    while (*var_name == ' ') var_name++;
    while (*var_value == ' ') var_value++;
    
    if (strcmp(var_name, "io_slowdown") == 0) {
        int value = atoi(var_value);
        if (value < 0) {
            logerror_fmt("io_slowdown must be >= 0");
            return -1;
        }
        sfx_set_io_slowdown(value);
        printf("io_slowdown = %d\n", value);
        return 0;
    } else if (strcmp(var_name, "loglevel") == 0) {
        int value = atoi(var_value);
        if (value < 0 || value > 4) {
            logerror_fmt("loglevel must be between 0 and 4");
            return -1;
        }
        set_loglevel(value);
        printf("loglevel = %d\n", value);
        return 0;
    } else if (strcmp(var_name, "drive") == 0) {
        sfx_setDrive(var_value);
        printf("drive = %s\n", var_value);
        return 0;
    } else if (strcmp(var_name, "partition") == 0) {
        int part = atoi(var_value);
        const char* drive = sfx_getCurrentDrive();
        
        // Check if partition is valid before switching
        if (drive && !sfx_isValidPartition(drive, part)) {
            logerror_fmt("Invalid partition: %d", part);
            return -1;
        }
        
        // Partition is valid, switch to it
        sfx_setPartition(part);
        extern int partition_number;
        extern int use_specific_partition;
        partition_number = part;
        use_specific_partition = 1;
        
        // Update drive CWD with new partition
        extern DriveCwd* get_current_drive_cwd(void);
        DriveCwd* cwd = get_current_drive_cwd();
        if (cwd) {
            cwd->partition = part;
        }
        
        printf("partition = %d\n", part);
        return 0;
    } else if (strcmp(var_name, "password") == 0) {
        loglog("Setting drive password");
        int result = SFDiskSetPassword(var_value);
        if (result != 0) {
            logerror_fmt("Failed to set drive password (error code: %d, %s)", 
                result, getErrorName(result));
            return -1;
        }
        loginfo("Set drive password");
        printf("password = (set)\n");
        free(args_copy);
        return 0;
    } else {
        logerror_fmt("Unknown system variable: %s", var_name);
        free(args_copy);
        return -1;
    }
}

static const char* get_aliases[] = { NULL };

const CommandDescriptor cmd_get_desc = {
    .name = "get",
    .aliases = get_aliases,
    .min_prefix_len = 2,
    .description = "Get system variable value",
    .usage = "get [variable]",
    .help_text = "Gets the value of a system variable.\n  Variables: io_slowdown, loglevel, drive, partition, password\n  Example: get io_slowdown\n           get (list all variables)",
    .execute = cmd_get
};

static const char* set_aliases[] = { NULL };

const CommandDescriptor cmd_set_desc = {
    .name = "set",
    .aliases = set_aliases,
    .min_prefix_len = 2,
    .description = "Set system variable value",
    .usage = "set <variable>=<value>",
    .help_text = "Sets the value of a system variable.\n  Variables: io_slowdown, loglevel, drive, partition, password\n  Example: set io_slowdown=100\n           set loglevel=3\n           set drive=A:\n           set partition=1\n           set password=secret123",
    .execute = cmd_set
};

