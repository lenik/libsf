#include "../sf-cmd.h"
#include "fsshellx.h"
#include "sf-api.h"
#include "sf-base.h"
#include <bas/log/uselog.h>
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>

static void loglasterror(void) {
    DWORD error = shx_get_last_error();
    if (error != 0) {
        const char *error_name = getErrorName((int)error);
        logerror_fmt("fix: Last error: %s (%lu, %lXh)", error_name, (unsigned long)error, (unsigned long)error);
    }
}

static int fix_drive(char drive, const char* password) {
    char drive_str[4] = {drive, ':', '\0', '\0'};
    
    loglog_fmt("fix: Testing drive %s with SFDiskOpen (without autofix)", drive_str);
    
    // Step 1: Test the drive with SFDiskOpen (without autofix)
    int test_result = SFDiskOpen(drive_str, password);
    
    if (test_result == 0) {
        loglog_fmt("fix: SFDiskOpen succeeded - drive is already fixed");
        iprintf_ln("Status: Already fixed (no autofix needed)");
        
        // Close the drive
        loglog_fmt("fix: Closing drive %s", drive_str);
        SFDiskClose();
        loglog_fmt("fix: Drive %s closed", drive_str);
        
        return 0;
    } else {
        loglog_fmt("fix: SFDiskOpen failed (error: %d) - drive needs autofix", test_result);
        iprintf_ln("Status: Test failed (error: %d), attempting autofix...", test_result);
        
        // Make sure drive is closed before trying shx_open
        SFDiskClose();
        
        // Step 2: Initialize shx and open with autofix=true
        loglog_fmt("fix: Initializing shx");
        TFSHandle handle = shx_init();
        if (handle == 0) {
            logerror_fmt("fix: Failed to initialize shx");
            iprintf_ln("Error: Failed to initialize FSShell library");
            return -1;
        }
        
        loglog_fmt("fix: Opening drive %c with shx_open_ex2 (autofix=true, base_sector_offset=0)", drive);
        
        // Use shx_open_ex2 with autofix=true, base_sector_offset=0
        BOOL open_result = shx_open_ex2(drive, password, 0, TRUE);
        
        if (open_result) {
            loglog_fmt("fix: shx_open_ex2 succeeded with autofix");
            iprintf_ln("Status: Fixed successfully with autofix");
            
            // Close the drive
            loglog_fmt("fix: Closing drive %s", drive_str);
            BOOL close_result = shx_close();
            if (!close_result) {
                logwarn_fmt("fix: shx_close returned FALSE");
            }
            loglog_fmt("fix: Drive %s closed", drive_str);
            
            return 0;
        } else {
            loglasterror();
            logerror_fmt("fix: shx_open_ex2 failed");
            iprintf_ln("Error: Failed to open drive with autofix");
            return -1;
        }
    }
}

int cmd_fix(int argc, char** argv) {
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"password", required_argument, 0, 'p'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    
    char drives[256] = {0};
    int target_drive_count = 0;
    int all_drives = 0;
    int show_help_flag = 0;
    const char* password = NULL;

    drive_config *config = require_config();
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "ab:p:vqh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'a':
                all_drives = 1;
                break;
            case 'b':
                if (parser.optarg && strlen(parser.optarg) >= 1) {
                    char target_drive = toupper(parser.optarg[0]);
                    if (target_drive < 'A' || target_drive > 'Z') {
                        fprintf(stderr, "fix: Invalid drive letter: %c\n", target_drive);
                        return -1;
                    }
                    drives[target_drive_count++] = target_drive;
                } else {
                    fprintf(stderr, "fix: -b requires a drive letter\n");
                    return -1;
                }
                break;
            case 'p':
                password = parser.optarg;
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'h':
                show_help_flag = 1;
                break;
            case '?':
                return -1;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: fix [-b DRIVE] [-a|--all] [-p PASSWORD] [-v|--verbose] [-q|--quiet]\n");
        printf("Fix drives by testing and applying autofix if needed.\n\n");
        printf("Options:\n");
        printf("  -b DRIVE        specify drive letter to fix (default: first available drive)\n");
        printf("  -a, --all       fix all available drives\n");
        printf("  -p PASSWORD     specify password (default: from config or '123456')\n");
        printf("  -v, --verbose   increase verbose level\n");
        printf("  -q, --quiet     decrease verbose level\n");
        printf("  -h, --help      show this help message\n");
        return 0;
    }
    
    sfx_stop(config);
    
    /* Initialize SH (shx_* functions will auto-initialize, but we do it explicitly here) */
    TFSHandle handle = shx_init();
    if (handle == 0) {
        logerror("fix: Failed to initialize FSShell library.");
        return -1;
    }
    
    bool use_first_drive = target_drive_count == 0 && !all_drives;
    if (all_drives || use_first_drive) {
        if (!shx_get_drive_list(drives)) {
            logerror_fmt("fix: Failed to get drive list");
            fprintf(stderr, "fix: Failed to get drive list\n");
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        target_drive_count = strlen(drives);
    }
    if (use_first_drive) {
        char first_drive = 0;
        for (int i = 0; i < target_drive_count && drives[i] != '\0'; i++) {
            if (drives[i] != ' ') {
                first_drive = drives[i];
                break;
            }
        }
        
        if (first_drive == 0) {
            fprintf(stderr, "fix: No drives available\n");
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        target_drive_count = 1;
        drives[0] = first_drive;
    }

    int success_count = 0;
    int fail_count = 0;
    for (int i = 0; i < target_drive_count; i++) {
        if (i != 0)
            printf("\n");

        iprintf_ln("=== Drive %c: Fix ===", drives[i]);
        ibegin();
        
        // Get password for this drive
        const char* drive_password = password;
        if (drive_password == NULL && config) {
            char drive_buf[4] = {drives[i], ':', '\0', '\0'};
            drive_config_drive(config, drive_buf);
            if (drive_config_loadDefaultPassword(config)) {
                drive_password = config->password;
            } else {
                drive_password = "123456";
            }
        }
        
        int result = fix_drive(drives[i], drive_password);
        if (result != 0) {
            fail_count++;
        } else {
            success_count++;
        }
        iend();
    }
    
    shx_uninit();
    sfx_start(config);
    
    printf("\nfix: Completed - %d succeeded, %d failed\n", success_count, fail_count);
    return (fail_count > 0) ? -1 : 0;
}

static const char* fix_aliases[] = { NULL };

const CommandDescriptor cmd_fix_desc = {
    .name = "fix",
    .aliases = fix_aliases,
    .min_prefix_len = 2,
    .description = "Fix a drive with optional autofix",
    .usage = "fix [-b DRIVE] [-a|--all] [-p PASSWORD] [-v|--verbose] [-q|--quiet]",
    .help_text = "Fixes drives by testing and applying autofix if needed.\n"
                 "  - First tests the drive with SFDiskOpen (without autofix)\n"
                 "  - If test fails, opens the drive with shx_open_ex2 (autofix=true)\n"
                 "  - Closes the drive after opening\n"
                 "  - Use -b DRIVE to specify a drive, or -a/--all for all drives\n"
                 "  - Default: first available drive\n"
                 "  - Use -v/--verbose for detailed logging\n"
                 "  - Use -q/--quiet to decrease logging level\n"
                 "  - Use -p/--password to specify password (default: from config or '123456')\n"
                 "\n"
                 "Options:\n"
                 "  -b DRIVE        specify drive letter to fix (default: first available drive)\n"
                 "  -a, --all       fix all available drives\n"
                 "  -v, --verbose   increase verbose level\n"
                 "  -q, --quiet     decrease verbose level\n"
                 "\n"
                 "Examples:\n"
                 "  fix\n"
                 "  fix -b A\n"
                 "  fix -a\n"
                 "  fix -b A -p mypassword -v",
    .execute = cmd_fix
};
