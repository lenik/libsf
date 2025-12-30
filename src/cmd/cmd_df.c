#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>
#include "sf-api.h"
#include "cdrom.h"
#include "logging.h"
#ifdef __linux__
#include <sys/stat.h>
#include <unistd.h>
#endif

// Color codes for progress bar
#define BAR_COLOR_GREEN  "\033[1;32m"  // Bright green
#define BAR_COLOR_YELLOW "\033[1;33m"  // Bright yellow
#define BAR_COLOR_RED    "\033[1;31m"  // Bright red
#define BAR_COLOR_RESET  "\033[0m"

// Structure to store a row of df data
typedef struct {
    char drive[4];
    char part_str[16];  // "CDROM" or partition number as string
    int64_t total_mb;
    int64_t used_mb;
    int64_t free_mb;
    int use_percent;
} df_row_t;

// Helper function to calculate number of digits in a number
static int count_digits(int64_t n) {
    if (n == 0) return 1;
    int count = 0;
    if (n < 0) {
        count++;  // minus sign
        n = -n;
    }
    while (n > 0) {
        count++;
        n /= 10;
    }
    return count;
}

// Helper function to generate colored progress bar
static void generate_progress_bar(int percent, char* bar, size_t bar_size) {
    const int bar_width = 10;
    int filled = (percent * bar_width) / 100;
    if (filled > bar_width) filled = bar_width;
    
    const char* color;
    if (percent <= 70) {
        color = BAR_COLOR_GREEN;
    } else if (percent <= 90) {
        color = BAR_COLOR_YELLOW;
    } else {
        color = BAR_COLOR_RED;
    }
    
    int pos = 0;
    pos += snprintf(bar + pos, bar_size - pos, "%s", color);
    for (int i = 0; i < filled && pos < (int)bar_size - 10; i++) {
        pos += snprintf(bar + pos, bar_size - pos, "█");
    }
    for (int i = filled; i < bar_width && pos < (int)bar_size - 10; i++) {
        pos += snprintf(bar + pos, bar_size - pos, "░");
    }
    pos += snprintf(bar + pos, bar_size - pos, "%s", BAR_COLOR_RESET);
}

int cmd_df(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    // Get available drives
    char drives[256] = {0};
    int drive_count = SFDiskGetDrives(drives, sizeof(drives));
    
    if (drive_count <= 0) {
        logerror_fmt("No drives available");
        return -1;
    }
    
    // Array to collect all rows
    df_row_t rows[256];
    int row_count = 0;
    
    // Save current drive state
    const char* current_drive = sfx_getCurrentDrive();
    const char* current_password = sfx_getCurrentPassword();
    char saved_drive[256] = {0};
    char saved_password[256] = {0};
    int was_drive_open = 0;  // Track if drive was open before
    
    if (current_drive) {
        strncpy(saved_drive, current_drive, sizeof(saved_drive) - 1);
        saved_drive[sizeof(saved_drive) - 1] = '\0';
        was_drive_open = 1;  // Assume drive was open if we have a current drive
    }
    if (current_password) {
        strncpy(saved_password, current_password, sizeof(saved_password) - 1);
        saved_password[sizeof(saved_password) - 1] = '\0';
    }
    
    // Close current drive if open (needed before opening other drives)
    if (was_drive_open) {
        SFDiskClose();
    }
    
    // Iterate through drives
    for (int i = 0; i < drive_count && drives[i] != '\0'; i++) {
        if (check_sigint()) {
            // Restore original drive state before exiting
            SFDiskClose();
            if (was_drive_open && saved_drive[0] != '\0') {
                sfx_setDrive(saved_drive);
                if (saved_password[0] != '\0') {
                    sfx_setPassword(saved_password);
                }
                const char* restore_pwd = saved_password[0] != '\0' ? saved_password : "123456";
                SFDiskOpen(saved_drive, restore_pwd);
            }
            return -1;  // Interrupted
        }
        
        char drive[4] = {drives[i], ':', '\0', '\0'};
        
        // Close any previously opened drive before opening a new one
        SFDiskClose();
        
        // Try to get password - try default password for this drive
        const char* pwd = NULL;
        sfx_setDrive(drive);
        if (sfx_loadDefaultPassword()) {
            pwd = sfx_getCurrentPassword();
        } else {
            // Use default password
            pwd = "123456";
        }
        
        int open_err = SFDiskOpen(drive, pwd);
        if (open_err != 0) {
            // Skip this drive if we can't open it
            continue;
        }
        
        // Get LUN info list to filter out CDROM partitions
        struct TFSLUNInfoList lun_list;
        int lun_err = SFDiskGetLUNInfoList(drive, &lun_list);
        if (lun_err != 0) {
            // Skip this drive if we can't get LUN info
            continue;
        }
        
        // Collect all partitions including CDROM (m_Type: 0=Invalid, 1=CDROM, 2=Public, 3=Secure, 4=Hidden)
        struct {
            int index;
            int type;
            int is_cdrom;
        } all_partitions[16];
        int partition_count = 0;
        int list_size = sizeof(lun_list.m_List) / sizeof(lun_list.m_List[0]);
        
        // First pass: collect CDROM partitions
        for (int j = 0; j < list_size && partition_count < 16; j++) {
            if (lun_list.m_List[j].m_Type == 1 && lun_list.m_List[j].m_Size != 0) {
                all_partitions[partition_count].index = j;
                all_partitions[partition_count].type = lun_list.m_List[j].m_Type;
                all_partitions[partition_count].is_cdrom = 1;
                partition_count++;
            }
        }
        
        // Second pass: collect non-CDROM partitions
        for (int j = 0; j < list_size && partition_count < 16; j++) {
            if (lun_list.m_List[j].m_Type != 0 && 
                lun_list.m_List[j].m_Type != 1 && 
                lun_list.m_List[j].m_Size != 0) {
                all_partitions[partition_count].index = j;
                all_partitions[partition_count].type = lun_list.m_List[j].m_Type;
                all_partitions[partition_count].is_cdrom = 0;
                partition_count++;
            }
        }
        
        if (partition_count > 0) {
            // List all partitions
            int non_cdrom_seq = 0;  // Sequential partition number for non-CDROM partitions
            for (int j = 0; j < partition_count; j++) {
                if (check_sigint()) {
                    SFDiskClose();
                    // Restore original drive state
                    if (was_drive_open && saved_drive[0] != '\0') {
                        sfx_setDrive(saved_drive);
                        if (saved_password[0] != '\0') {
                            sfx_setPassword(saved_password);
                        }
                        const char* restore_pwd = saved_password[0] != '\0' ? saved_password : "123456";
                        SFDiskOpen(saved_drive, restore_pwd);
                    }
                    return -1;  // Interrupted
                }
                
                int actual_lun = all_partitions[j].index;
                int64_t total = 0, free = 0;
                char root_path[16];
                
                if (all_partitions[j].is_cdrom) {
                    // CDROM: use the LUN index directly, but show "CDROM" instead of partition number
                    // CDROM partitions use their LUN index as the path
                    snprintf(root_path, sizeof(root_path), "%d:/", actual_lun);
                    logdebug_fmt("df: processing CDROM partition at LUN %d, path: %s", actual_lun, root_path);
                    
                    int err = SFGetCapacity(root_path, &total, &free);
                    logdebug_fmt("df: SFGetCapacity(%s) => err=%d, total=%lld, free=%lld", 
                                root_path, err, (long long)total, (long long)free);
                    
                    // Try to get additional size info from system device
                    int64_t system_size = 0;
                    char szSerial[256] = {0};
                    int sn_ret = SFDiskGetSN(drive, szSerial, sizeof(szSerial) - 1);
                    logdebug_fmt("df: SFDiskGetSN(%s) => ret=%d", drive, sn_ret);
                    
                    cdrom_info cdrom_info;
                    int cdrom_found = 0;
                    
                    if (sn_ret > 0) {
                        // Ensure null termination
                        if (sn_ret >= (int)sizeof(szSerial)) {
                            szSerial[sizeof(szSerial) - 1] = '\0';
                        } else {
                            szSerial[sn_ret] = '\0';
                        }
                        logdebug_fmt("df: drive serial number: %s", szSerial);
                        
#ifdef __linux__
                        // Find CDROM device by serial
                        logdebug_fmt("df: searching for CDROM device with serial: %s", szSerial);
                        if (find_cdrom_by_serial(szSerial, &cdrom_info) == 0) {
                            cdrom_found = 1;
                            loginfo_fmt("df: found CDROM device: %s (%s)", 
                                       cdrom_info.device_path, cdrom_info.device_name);
                            
                            // Try to get size from /sys/block/sr*/size (in 512-byte sectors)
                            char size_path[512];
                            snprintf(size_path, sizeof(size_path), "/sys/block/%s/size", cdrom_info.device_name);
                            logdebug_fmt("df: reading system size from: %s", size_path);
                            FILE* fp = fopen(size_path, "r");
                            if (fp) {
                                char size_str[64] = {0};
                                if (fgets(size_str, sizeof(size_str) - 1, fp)) {
                                    // Size is in 512-byte sectors
                                    system_size = strtoll(size_str, NULL, 10) * 512;
                                    loginfo_fmt("df: system CDROM size: %lld bytes (%lld MB)", 
                                               (long long)system_size, (long long)(system_size / (1024 * 1024)));
                                }
                                fclose(fp);
                            } else {
                                logdebug_fmt("df: failed to open size file: %s", size_path);
                            }
                        } else {
                            logdebug_fmt("df: no CDROM device found matching serial: %s", szSerial);
                        }
#endif
                    } else {
                        logdebug_fmt("df: failed to get serial number for drive %s", drive);
                    }
                    
                    // Use system size if available, otherwise use SF capacity
                    int64_t display_total = total;
                    int64_t display_used = 0;
                    int64_t display_free = 0;
                    int display_use_percent = 0;
                    
                    if (system_size > 0) {
                        // Use system size for CDROM
                        loginfo_fmt("df: using system size for CDROM: %lld MB (SF: %lld MB)", 
                                   (long long)(system_size / (1024 * 1024)),
                                   (long long)(total / (1024 * 1024)));
                        display_total = system_size;
                        
                        // Try to get used size from ISO headers
                        int64_t iso_used_size = -1;
                        if (cdrom_found) {
                            // Try device_path first, then cdrom_path
                            const char* dev_path = cdrom_info.device_path;
                            if (strlen(cdrom_info.cdrom_path) > 0) {
                                dev_path = cdrom_info.cdrom_path;
                            }
                            iso_used_size = get_cdrom_used_size_from_iso(dev_path);
                        }
                        
                        if (iso_used_size > 0) {
                            // Use ISO header size for used
                            display_used = iso_used_size;
                            display_free = 0;  // CDROM free size is always 0
                            display_use_percent = system_size > 0 ? (int)((display_used * 100) / system_size) : 0;
                            loginfo_fmt("df: CDROM used size from ISO headers: %lld MB", 
                                       (long long)(display_used / (1024 * 1024)));
                        } else if (err == 0) {
                            // Fallback: calculate used/free based on SF capacity ratio
                            if (total > 0) {
                                int64_t sf_used = total - free;
                                // Scale used proportionally to system size
                                display_used = (system_size * sf_used) / total;
                                display_free = 0;  // CDROM free size is always 0
                                display_use_percent = system_size > 0 ? (int)((display_used * 100) / system_size) : 0;
                            } else {
                                display_used = 0;
                                display_free = 0;
                                display_use_percent = 0;
                            }
                        } else {
                            // SFGetCapacity failed, show system size with unknown used
                            display_used = 0;
                            display_free = 0;
                            display_use_percent = 0;
                        }
                    } else if (err == 0) {
                        // No system size, use SF capacity
                        display_total = total;
                        
                        // Try to get used size from ISO headers
                        int64_t iso_used_size = -1;
                        if (cdrom_found) {
                            const char* dev_path = cdrom_info.device_path;
                            if (strlen(cdrom_info.cdrom_path) > 0) {
                                dev_path = cdrom_info.cdrom_path;
                            }
                            iso_used_size = get_cdrom_used_size_from_iso(dev_path);
                        }
                        
                        // Validate ISO size is reasonable (not more than 2x total, and not negative)
                        if (iso_used_size > 0 && iso_used_size <= total && iso_used_size < (2LL * 1024 * 1024 * 1024 * 1024)) {
                            // Use ISO header size for used (validate it's not larger than total)
                            display_used = iso_used_size;
                            display_free = 0;  // CDROM free size is always 0
                            display_use_percent = total > 0 ? (int)((display_used * 100) / total) : 0;
                            loginfo_fmt("df: CDROM used size from ISO headers: %lld MB", 
                                       (long long)(display_used / (1024 * 1024)));
                        } else if (iso_used_size > 0) {
                            // ISO size is larger than total, something's wrong - use fallback
                            logwarn_fmt("df: ISO header size (%lld MB) larger than total (%lld MB), using fallback", 
                                       (long long)(iso_used_size / (1024 * 1024)),
                                       (long long)(total / (1024 * 1024)));
                            // Fall through to use SF used
                        } else {
                            display_used = total - free;
                            display_free = 0;  // CDROM free size is always 0
                            display_use_percent = total > 0 ? (int)((display_used * 100) / total) : 0;
                        }
                    } else {
                        logwarn_fmt("df: failed to get CDROM capacity (err=%d) and no system size available", err);
                        continue;  // Skip this partition
                    }
                    
                    logdebug_fmt("df: CDROM display - total=%lld MB, used=%lld MB, free=%lld MB, use=%d%%", 
                                (long long)(display_total / (1024 * 1024)),
                                (long long)(display_used / (1024 * 1024)),
                                (long long)(display_free / (1024 * 1024)),
                                display_use_percent);
                    
                    // Store row data
                    if (row_count < 256) {
                        strncpy(rows[row_count].drive, drive, sizeof(rows[row_count].drive) - 1);
                        rows[row_count].drive[sizeof(rows[row_count].drive) - 1] = '\0';
                        strncpy(rows[row_count].part_str, "CDROM", sizeof(rows[row_count].part_str) - 1);
                        rows[row_count].part_str[sizeof(rows[row_count].part_str) - 1] = '\0';
                        rows[row_count].total_mb = display_total / (1024 * 1024);
                        rows[row_count].used_mb = display_used / (1024 * 1024);
                        rows[row_count].free_mb = display_free / (1024 * 1024);
                        rows[row_count].use_percent = display_use_percent;
                        row_count++;
                    }
                } else {
                    // Non-CDROM: use sequential partition number
                    snprintf(root_path, sizeof(root_path), "%d:/", non_cdrom_seq);
                    int err = SFGetCapacity(root_path, &total, &free);
                    if (err == 0) {
                        int64_t used = total - free;
                        int use_percent = total > 0 ? (int)((used * 100) / total) : 0;
                        
                        // Store row data
                        if (row_count < 256) {
                            strncpy(rows[row_count].drive, drive, sizeof(rows[row_count].drive) - 1);
                            rows[row_count].drive[sizeof(rows[row_count].drive) - 1] = '\0';
                            snprintf(rows[row_count].part_str, sizeof(rows[row_count].part_str), "%d", non_cdrom_seq);
                            rows[row_count].total_mb = total / (1024 * 1024);
                            rows[row_count].used_mb = used / (1024 * 1024);
                            rows[row_count].free_mb = free / (1024 * 1024);
                            rows[row_count].use_percent = use_percent;
                            row_count++;
                        }
                    }
                    non_cdrom_seq++;
                }
            }
        }
        
        // Close the drive after querying
        SFDiskClose();
    }
    
    // Calculate column widths from data
    int width_drive = (int)strlen("Drive");
    int width_part = (int)strlen("Part");
    int width_total = (int)strlen("Total (MB)");
    int width_used = (int)strlen("Used (MB)");
    int width_free = (int)strlen("Free (MB)");
    int width_use_percent = 4;  // "100%" = 4 chars
    
    for (int i = 0; i < row_count; i++) {
        int len = (int)strlen(rows[i].drive);
        if (len > width_drive) width_drive = len;
        
        len = (int)strlen(rows[i].part_str);
        if (len > width_part) width_part = len;
        
        int digits = count_digits(rows[i].total_mb);
        if (digits > width_total) width_total = digits;
        
        digits = count_digits(rows[i].used_mb);
        if (digits > width_used) width_used = digits;
        
        digits = count_digits(rows[i].free_mb);
        if (digits > width_free) width_free = digits;
    }
    
    // Print header
    printf("%-*s   %-*s   %*s   %*s   %*s   %*s   %s\n",
           width_drive, "Drive",
           width_part, "Part",
           width_total, "Total (MB)",
           width_used, "Used (MB)",
           width_free, "Free (MB)",
           width_use_percent, "Use%",
           "Bar");
    
    // Print separator line
    int sep_len = width_drive + 3 + width_part + 3 + width_total + 3 + 
                  width_used + 3 + width_free + 3 + width_use_percent + 3 + 10;
    for (int i = 0; i < sep_len; i++) {
        printf("-");
    }
    printf("\n");
    
    // Print all rows
    for (int i = 0; i < row_count; i++) {
        char bar[32];
        generate_progress_bar(rows[i].use_percent, bar, sizeof(bar));
        printf("%-*s   %-*s   %*lld   %*lld   %*lld   %*d%%   %s\n",
               width_drive, rows[i].drive,
               width_part, rows[i].part_str,
               width_total, (long long)rows[i].total_mb,
               width_used, (long long)rows[i].used_mb,
               width_free, (long long)rows[i].free_mb,
               width_use_percent, rows[i].use_percent,
               bar);
    }
    
    // Restore original drive state
    // Make sure we close any drive that might still be open
    SFDiskClose();
    
    if (was_drive_open && saved_drive[0] != '\0') {
        sfx_setDrive(saved_drive);
        if (saved_password[0] != '\0') {
            sfx_setPassword(saved_password);
        }
        // Reopen the original drive
        const char* restore_pwd = saved_password[0] != '\0' ? saved_password : "123456";
        SFDiskOpen(saved_drive, restore_pwd);
    }
    
    return 0;
}

static const char* df_aliases[] = { NULL };

const CommandDescriptor cmd_df_desc = {
    .name = "df",
    .aliases = df_aliases,
    .min_prefix_len = 2,
    .description = "List drives and partitions with size information",
    .usage = "df",
    .help_text = "Lists all available drives and partitions with total, used, and free space.",
    .execute = cmd_df
};

