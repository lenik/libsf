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

static void loglasterror(void) {
    DWORD error = shx_get_last_error();
    if (error != 0) {
        const char *error_name = getErrorName((int)error);
        logerror_fmt("probe: Last error: %s (%lu, %lXh)", error_name, (unsigned long)error, (unsigned long)error);
    }
}

static void print_drive_speed(char drive) {
    char drive_str[4] = {drive, ':', '\0', '\0'};
    DWORD speed_status = shx_get_drive_speed(drive_str);
    const char* speed_msg = NULL;
    
    switch ((int)speed_status) {
        case SPEED_ERROR_DEVICE:
            speed_msg = "Device error";
            break;
        case SPEED_ERROR_BADHUB:
            speed_msg = "HUB port does not support USB 2.0";
            break;
        case SPEED_ERROR_BADDEVICE:
            speed_msg = "USB device does not support USB 2.0";
            break;
        case SPEED_USB2_0:
            speed_msg = "USB 2.0 (both device and HUB port support USB 2.0)";
            break;
        default:
            speed_msg = "Unknown status";
            break;
    }
    
    iprintf_ln("%s", speed_msg);
}

// static void print_read_write_speed(void) {
//     DWORD read_speed = shx_get_read_speed();
//     DWORD write_speed = shx_get_write_speed();
//     iprintf_ln("Read Speed: %lu bytes/s", (unsigned long)read_speed);
//     iprintf_ln("Write Speed: %lu bytes/s", (unsigned long)write_speed);
// }

static void print_max_transsize(void) {
    DWORD max_size = shx_get_max_trans_size();
    if (max_size > 0) {
        iprintf_ln("Max Transfer Size: %lu bytes (%.2f KB)", 
               (unsigned long)max_size, max_size / 1024.0);
    } else {
        iprintf_ln("Max Transfer Size: (unknown)");
    }
}

static void print_serial_number(char drive) {
    char drive_str[4] = {drive, ':', '\0', '\0'};
    char serial[256] = {0};
    
    /* Note: shx_get_device_serial_number may need the drive to be loaded first.
     * We'll try to get it, but it might fail if the drive isn't open. */
    if (shx_get_device_serial_number(serial)) {
        iprintf_ln("%s", serial);
    } else {
        iprintf_ln("(not available)");
    }
}

static void print_connection_address(char drive) {
    char drive_str[4] = {drive, ':', '\0', '\0'};
    DWORD bus_num = 0;
    DWORD dev_addr = 0;
    
    if (shx_get_drive_device_connection_address(drive_str, &bus_num, &dev_addr)) {
        iprintf_ln("Bus: %lu, Device: %lu", (unsigned long)bus_num, (unsigned long)dev_addr);
    } else {
        iprintf_ln("(not available)");
        loglasterror();
    }
}

static void print_space_info(char drive) {
    char drive_str[4] = {drive, ':', '\0', '\0'};
    int64_t capacity = 0;
    
    // Get total capacity using SFDiskGetCapacity
    int result = SFDiskGetCapacity(drive_str, &capacity);
    if (result == 0 && capacity > 0) {
        double capacity_gb = capacity / (1024.0 * 1024.0 * 1024.0);
        double capacity_mb = capacity / (1024.0 * 1024.0);
        if (capacity_gb >= 1.0) {
            iprintf_ln("Total Capacity: %.2f GB (%.2f MB, %lld bytes)", 
                   capacity_gb, capacity_mb, (long long)capacity);
        } else {
            iprintf_ln("Total Capacity: %.2f MB (%lld bytes)", 
                   capacity_mb, (long long)capacity);
        }
    } else {
        iprintf_ln("(not available)");
        if (result != 0) {
            logerror_fmt("probe: SFDiskGetCapacity failed with error: %d", result);
        }
    }
    
    // Try to get detailed free space information using shx_get_disk_free_space_ex
    // This requires the drive to be opened/loaded, so it might not work
    TLargeInteger free_bytes = 0;
    TLargeInteger total_bytes = 0;
    TLargeInteger total_free_bytes = 0;
    
    char root_path[4] = {'/', '\0', '\0', '\0'};
    if (shx_get_disk_free_space_ex(root_path, &free_bytes, &total_bytes, &total_free_bytes)) {
        uint64_t free_val = (uint64_t)free_bytes;
        uint64_t total_val = (uint64_t)total_bytes;
        
        if (total_val > 0) {
            double free_gb = free_val / (1024.0 * 1024.0 * 1024.0);
            double total_gb = total_val / (1024.0 * 1024.0 * 1024.0);
            double used_gb = (total_val - free_val) / (1024.0 * 1024.0 * 1024.0);
            int use_percent = (int)(((total_val - free_val) * 100) / total_val);
            
            if (total_gb >= 1.0) {
                iprintf_ln("Free Space: %.2f GB (%.2f GB used, %d%%)", 
                       free_gb, used_gb, use_percent);
            } else {
                double free_mb = free_val / (1024.0 * 1024.0);
                double used_mb = (total_val - free_val) / (1024.0 * 1024.0);
                iprintf_ln("Free Space: %.2f MB (%.2f MB used, %d%%)", 
                       free_mb, used_mb, use_percent);
            }
        }
    } else {
        // Free space info not available (drive might not be opened)
        loglog_fmt("probe: Free space information not available (drive may need to be opened)");
    }
}

static void print_common_area_info(char drive) {
    DWORD sector_len = shx_get_sector_len_common_area();
    DWORD sector_count = shx_get_sector_count_common_area();
        
    if (sector_len > 0 && sector_count > 0) {
        uint64_t total_size = (uint64_t)sector_len * sector_count;
        iprintf_ln("Sector Length: %lu bytes", (unsigned long)sector_len);
        iprintf_ln("Sector Count: %lu", (unsigned long)sector_count);
        iprintf_ln("Total Size: %llu bytes (%.2f MB)", 
               (unsigned long long)total_size, total_size / (1024.0 * 1024.0));
    } else {
        iprintf_ln("(common area not available - drive may need to be loaded)");
    }
}

static void print_user_list(void) {
    char user_list[4096] = {0};
    DWORD value_len = sizeof(user_list) - 1;
    
    if (shx_get_user_list(user_list, &value_len)) {
        if (value_len > 0 && user_list[0] != '\0') {
            /* User list is typically semicolon-separated */
            char* token = strtok(user_list, ";");
            int count = 0;
            while (token != NULL) {
                iprintf_ln("%s", token);
                token = strtok(NULL, ";");
                count++;
            }
            if (count == 0) {
                iprintf_ln("(empty)");
            }
        } else {
            iprintf_ln("(empty)");
        }
    } else {
        iprintf_ln("User List: (failed to get - may need to be logged in)");
    }
}

static void print_current_logon_user(void) {
    char user_name[256] = {0};
    DWORD value_len = sizeof(user_name) - 1;
    
    if (shx_get_user_name(user_name, &value_len)) {
        if (value_len > 0 && user_name[0] != '\0') {
            iprintf_ln("Current Logon User: %s", user_name);
        } else {
            iprintf_ln("Current Logon User: (not logged in)");
        }
    } else {
        iprintf_ln("Current Logon User: (not logged in or failed to get)");
    }
}

static int probe_drive(char drive) {
    // Load drive first
    loglog_fmt("probe: Loading drive %c", drive);
    int ret = shx_load_drive(drive);

    if (!ret) {
        logerror_fmt("probe: Failed to load drive %c", drive);
        loglasterror();
        return -1;
    }
    
    loglog_fmt("probe: Drive %c loaded successfully", drive);
    
    iprintf_ln("[Device Information]");
    ibegin();
    print_serial_number(drive);
    print_connection_address(drive);
    iend();
    
    printf("\n");
    iprintf_ln("[Space Information]");
    ibegin();
    print_space_info(drive);
    iend();
    
    printf("\n");
    iprintf_ln("[Drive Speed]");
    ibegin();
    print_drive_speed(drive);
    iend();
    
    printf("\n");
    iprintf_ln("[Performance]");
    ibegin();
    // print_read_write_speed();
    print_max_transsize();
    iend();
    
    printf("\n");
    iprintf_ln("[Common Area]");
    ibegin();
    print_common_area_info(drive);
    iend();
    
    printf("\n");
    iprintf_ln("[User Information]");
    ibegin();
    print_user_list();
    print_current_logon_user();
    iend();

    // Unload drive
    loglog_fmt("probe: Unloading drive %c", drive);
    shx_unload_drive();
    
    return 0;
}

int cmd_probe(int argc, char** argv) {
    static struct option long_options[] = {
        {"all", no_argument, 0, 'a'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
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

    drive_config *config = require_config();
    
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "ab:vh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'a':
                all_drives = 1;
                break;
            case 'b':
                if (parser.optarg && strlen(parser.optarg) >= 1) {
                    char target_drive = toupper(parser.optarg[0]);
                    if (target_drive < 'A' || target_drive > 'Z') {
                        fprintf(stderr, "probe: Invalid drive letter: %c\n", target_drive);
                        return -1;
                    }
                    drives[target_drive_count++] = target_drive;
                } else {
                    fprintf(stderr, "probe: -b requires a drive letter\n");
                    return -1;
                }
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
        printf("Usage: probe [-b DRIVE] [-a|--all] [-v|--verbose] [-q|--quiet]\n");
        printf("Probe and display FSShell information.\n\n");
        printf("Options:\n");
        printf("  -b DRIVE        specify drive letter to probe (default: first available drive)\n");
        printf("  -a, --all       probe all available drives\n");
        printf("  -v, --verbose   increase verbose level\n");
        printf("  -q, --quiet     decrease verbose level\n");
        printf("  -h, --help      show this help message\n");
        return 0;
    }
    
    sfx_stop(config);

    /* Initialize SH (shx_* functions will auto-initialize, but we do it explicitly here) */
    TFSHandle handle = shx_init();
    if (handle == 0) {
        logerror("probe: Failed to initialize FSShell library.");
        return -1;
    }
    
    bool use_first_drive = target_drive_count == 0 && !all_drives;
    if (all_drives || use_first_drive) {
        if (!shx_get_drive_list(drives)) {
            logerror_fmt("probe: Failed to get drive list");
            fprintf(stderr, "probe: Failed to get drive list\n");
            shx_uninit();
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
            fprintf(stderr, "probe: No drives available\n");
            shx_uninit();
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

        iprintf_ln("=== Drive %c: Information ===", drives[i]);
        ibegin();
        int result = probe_drive(drives[i]);
        if (result != 0) {
            fail_count++;
        } else {
            success_count++;
        }
        iend();
    }
    
    shx_uninit();
    sfx_start(config);
    
    printf("\nprobe: Completed - %d succeeded, %d failed\n", success_count, fail_count);
    return (fail_count > 0) ? -1 : 0;
}

const CommandDescriptor cmd_probe_desc = {
    .name = "probe",
    .aliases = NULL,
    .min_prefix_len = 3,
    .description = "Probe and display FSShell information",
    .usage = "probe [-b DRIVE] [-a|--all] [-v|--verbose]",
    .help_text = "Display FSShell (SH) information including:\n"
                 "  - Drive list and drive speeds\n"
                 "  - Read/write speed settings\n"
                 "  - Max transfer size\n"
                 "  - Serial numbers\n"
                 "  - Common area information\n"
                 "  - User list and current logon user\n"
                 "\n"
                 "Options:\n"
                 "  -b DRIVE        specify drive letter to probe (default: first available drive)\n"
                 "  -a, --all       probe all available drives\n"
                 "  -v, --verbose   enable verbose logging\n"
                 "\n"
                 "Note: Some information may require drives to be loaded first.",
    .execute = cmd_probe
};
