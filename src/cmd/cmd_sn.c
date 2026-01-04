#include "sf-cmd.h"
#include "sf-api.h"
#include "sf-base.h"
#include "opt_parser.h"
#include <stdio.h>
#include <string.h>

static int print_serial_for_drive(const char* drive, int show_drive_label) {
    // Validate drive string
    if (!drive || strlen(drive) == 0) {
        logerror("sn: invalid drive string");
        return -1;
    }
    
    char szSerial[256] = {0};
    int ret = SFDiskGetSN(drive, szSerial, sizeof(szSerial) - 1);
    
    // SFDiskGetSN returns the length of the serial number string on success
    if (ret <= 0) {
        logerror_fmt("sn: failed to get serial number for drive %s (error code: %d, %s)", 
                     drive, ret, getErrorName(ret));
        return -1;
    }
    
    // Ensure null termination - always null-terminate the buffer
    // Cap ret to buffer size to prevent overflow
    if (ret >= (int)sizeof(szSerial) - 1) {
        ret = (int)sizeof(szSerial) - 1;
    }
    szSerial[ret] = '\0';
    // Also ensure the entire buffer is null-terminated
    szSerial[sizeof(szSerial) - 1] = '\0';
    
    // Validate that the serial number contains only printable characters
    // Check the actual length returned, not the buffer size
    int valid_len = 0;
    for (int i = 0; i < ret && i < (int)sizeof(szSerial) - 1; i++) {
        if (szSerial[i] == '\0') {
            // Found null terminator, this is the actual end
            valid_len = i;
            break;
        }
        if (szSerial[i] < 32 || szSerial[i] > 126) {
            // Found non-printable character, treat as error
            logerror_fmt("sn: invalid serial number data for drive %s (contains non-printable character 0x%02x at position %d)", 
                         drive, (unsigned char)szSerial[i], i);
            return -1;
        }
        valid_len = i + 1;
    }
    
    // Ensure we have a valid serial number (at least 1 character)
    if (valid_len == 0) {
        logerror_fmt("sn: empty serial number for drive %s", drive);
        return -1;
    }
    
    // Update ret to the validated length
    ret = valid_len;
    szSerial[ret] = '\0';
    
    // Print serial number (with drive label if requested)
    if (show_drive_label) {
        printf("%s: %s\n", drive, szSerial);
    } else {
        printf("%s\n", szSerial);
    }
    
    return 0;
}

int cmd_sn(int argc, char** argv) {
    int show_all = 0;
    int show_help = 0;
    
    // Note: getopt_long state is reset by sf-cmd.c before calling this function
    // We don't reset it here to avoid double-reset issues
    
    // Ensure argc and argv are valid
    if (argc < 1 || argv == NULL) {
        logerror("sn: invalid arguments");
        return -1;
    }
    
    // Validate that argv is properly null-terminated
    if (argv[argc] != NULL) {
        logerror_fmt("sn: argv[argc] is not NULL (argc=%d)", argc);
        return -1;
    }
    
    // Ensure argv[0] is the command name (should be "sn")
    if (argc > 0 && argv[0] && strcmp(argv[0], "sn") != 0) {
        logdebug_fmt("sn: warning: argv[0] is '%s', expected 'sn'", argv[0]);
    }

    opt_parser_t parser;
    opt_parser_init(&parser);
    parser.opterr = 0;  // Don't print errors ourselves
    
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int has_error = 0;
    // Only parse options if there are arguments (argc > 1, since argv[0] is command name)
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "ah", long_options, NULL)) != -1) {
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'h':
                show_help = 1;
                break;
            case '?':
                // Unknown option - check if optopt is valid
                if (parser.optopt != 0 && parser.optopt >= 32 && parser.optopt < 127) {
                    logerror_fmt("sn: invalid option: -%c (optopt=%d, optind=%d)", parser.optopt, parser.optopt, parser.optind);
                    // Also show the argument that caused the error
                    if (parser.optind > 0 && parser.optind - 1 < argc && argv[parser.optind - 1]) {
                        logerror_fmt("sn: problematic argument: '%s'", argv[parser.optind - 1]);
                    }
                } else if (parser.optind > 0 && parser.optind - 1 < argc && argv[parser.optind - 1]) {
                    logerror_fmt("sn: invalid option: %s (optind=%d)", argv[parser.optind - 1], parser.optind);
                } else {
                    logerror_fmt("sn: invalid option (optopt=%d, optind=%d, argc=%d)", parser.optopt, parser.optind, argc);
                }
                has_error = 1;
                break;
            default:
                break;
        }
    }
    
    if (has_error) {
        return -1;
    }
    
    if (show_help) {
        printf("Usage: sn [-a] [DRIVE...]\n");
        printf("Show serial number(s) of drive(s).\n\n");
        printf("Options:\n");
        printf("  -a, --all    show all drive's serial numbers\n");
        printf("  -h, --help   display this help and exit\n\n");
        printf("If DRIVE is specified, show serial numbers of specified drives.\n");
        printf("Otherwise, show the serial number of the default drive in use.\n");
        return 0;
    }
    
    // Save current drive state
    const char* current_drive = sfx_getCurrentDrive();
    char saved_drive[256] = {0};
    char saved_password[256] = {0};
    int was_drive_open = 0;
    
    if (current_drive) {
        strncpy(saved_drive, current_drive, sizeof(saved_drive) - 1);
        saved_drive[sizeof(saved_drive) - 1] = '\0';
        was_drive_open = 1;
    }
    const char* current_password = sfx_getCurrentPassword();
    if (current_password) {
        strncpy(saved_password, current_password, sizeof(saved_password) - 1);
        saved_password[sizeof(saved_password) - 1] = '\0';
    }
    
    int error_count = 0;
    
    if (show_all) {
        logdebug_fmt("sn: printing serial number for all drives");
        // Close current drive if open (needed before querying all drives)
        if (was_drive_open) {
            SFDiskClose();
        }
        
        // Show all drives
        char drives[256] = {0};
        int drive_count = SFDiskGetDrives(drives, sizeof(drives));
        
        if (drive_count <= 0) {
            logerror_fmt("sn: no drives available");
            error_count = 1;
        } else {
            // Iterate through all drives
            for (int i = 0; i < drive_count && drives[i] != '\0'; i++) {
                char drive[4] = {drives[i], ':', '\0', '\0'};
                if (print_serial_for_drive(drive, 1) != 0) {
                    error_count++;
                }
            }
        }
    } else if (parser.optind < argc) {
        logdebug_fmt("sn: printing serial number for specified drives");
        // Close current drive if open (needed before querying specified drives)
        if (was_drive_open) {
            SFDiskClose();
        }
        
        // Show specified drives
        for (int i = parser.optind; i < argc; i++) {
            char drive[4] = {0};
            // Handle both "A" and "A:" formats
            if (strlen(argv[i]) > 0) {
                drive[0] = argv[i][0];
                drive[1] = ':';
                drive[2] = '\0';
            } else {
                logerror_fmt("sn: invalid drive specification: %s", argv[i]);
                error_count++;
                continue;
            }
            
            loginfo_fmt("sn: printing serial number for drive %s", drive);
            if (print_serial_for_drive(drive, 1) != 0) {
                error_count++;
            }
        }
    } else {
        logdebug_fmt("sn: printing serial number for default drive");
        // Show default drive (no label) - must close before SFDiskGetSN
        // Close current drive if open (needed before querying serial number)
        if (was_drive_open) {
            SFDiskClose();
        }
        
        char drive_buf[4] = {0};
        const char* drive = NULL;
        
        // First, try to use current drive if available
        if (current_drive && strlen(current_drive) > 0) {
            // Ensure drive format is correct (should be "A:" format)
            drive_buf[0] = current_drive[0];
            drive_buf[1] = ':';
            drive_buf[2] = '\0';
            drive = drive_buf;
        } else if (use_specific_drive && strlen(drive_name) > 0) {
            // Ensure drive format is correct
            drive_buf[0] = drive_name[0];
            drive_buf[1] = ':';
            drive_buf[2] = '\0';
            drive = drive_buf;
        } else {
            // Try to load default drive
            if (sfx_loadDefaultDrive()) {
                const char* default_drive = sfx_getCurrentDrive();
                if (default_drive && strlen(default_drive) > 0) {
                    drive_buf[0] = default_drive[0];
                    drive_buf[1] = ':';
                    drive_buf[2] = '\0';
                    drive = drive_buf;
                }
            }
        }
        
        if (!drive || strlen(drive) == 0) {
            logerror_fmt("sn: no drive available");
            error_count = 1;
        } else {
            // Validate drive format before calling print_serial_for_drive
            if (strlen(drive) < 2 || drive[1] != ':') {
                logerror_fmt("sn: invalid drive format: %s (expected format: A:)", drive);
                error_count = 1;
            } else {
                if (print_serial_for_drive(drive, 0) != 0) {
                    error_count++;
                }
            }
        }
    }
    
    // Restore original drive state
    SFDiskClose();
    if (was_drive_open && saved_drive[0] != '\0') {
        sfx_setDrive(saved_drive);
        const char* restore_pwd = saved_password[0] != '\0' ? saved_password : "123456";
        SFDiskOpen(saved_drive, restore_pwd);
    }
    
    return (error_count > 0) ? -1 : 0;
}

const CommandDescriptor cmd_sn_desc = {
    .name = "sn",
    .aliases = NULL,
    .min_prefix_len = 2,
    .description = "Show serial number(s) of drive(s)",
    .usage = "sn [-a] [DRIVE...]",
    .help_text = "Show serial number(s) of drive(s).\n"
                 "  -a/--all: show all drive's serial numbers\n"
                 "  If DRIVE specified, show serial numbers of specified drives.\n"
                 "  Otherwise, show the serial number of the default drive in use.\n"
                 "  Example: sn\n"
                 "  Example: sn -a\n"
                 "  Example: sn A B",
    .execute = cmd_sn
};
