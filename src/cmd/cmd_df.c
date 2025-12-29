#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>
#include "sf-api.h"

int cmd_df(const char* args) {
    (void)args;
    
    // Get available drives
    char drives[256] = {0};
    int drive_count = SFDiskGetDrives(drives, sizeof(drives));
    
    if (drive_count <= 0) {
        fprintf(stderr, "No drives available\n");
        return -1;
    }
    
    printf("%-10s %-8s %-15s %-15s %-15s %s\n", 
           "Drive", "Part", "Total (MB)", "Used (MB)", "Free (MB)", "Use%");
    printf("------------------------------------------------------------------------\n");
    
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
        
        // Collect non-CDROM partitions (m_Type: 0=Invalid, 1=CDROM, 2=Public, 3=Secure, 4=Hidden)
        int non_cdrom_partitions[16];
        int non_cdrom_count = 0;
        int list_size = sizeof(lun_list.m_List) / sizeof(lun_list.m_List[0]);
        
        for (int j = 0; j < list_size && non_cdrom_count < 16; j++) {
            // Skip invalid (type 0) and CDROM (type 1) partitions
            if (lun_list.m_List[j].m_Type != 0 && 
                lun_list.m_List[j].m_Type != 1 && 
                lun_list.m_List[j].m_Size != 0) {
                // Store the actual LUN index, but we'll display sequential partition numbers
                non_cdrom_partitions[non_cdrom_count++] = j;
            }
        }
        
        if (non_cdrom_count > 0) {
            // List each non-CDROM partition with sequential partition numbers
            for (int j = 0; j < non_cdrom_count; j++) {
                int actual_lun = non_cdrom_partitions[j];
                int display_part = j;  // Sequential partition number (0, 1, 2, ...)
                int64_t total = 0, free = 0;
                char root_path[16];
                // Use actual LUN index for querying, but display sequential number
                snprintf(root_path, sizeof(root_path), "%d:/", j);
                int err = SFGetCapacity(root_path, &total, &free);
                if (err == 0) {
                    int64_t used = total - free;
                    int use_percent = total > 0 ? (int)((used * 100) / total) : 0;
                    printf("%-10s %-8d %-15lld %-15lld %-15lld %d%%\n",
                           drive, display_part,
                           (long long)(total / (1024 * 1024)),
                           (long long)(used / (1024 * 1024)),
                           (long long)(free / (1024 * 1024)),
                           use_percent);
                }
            }
        }
        
        // Close the drive after querying
        SFDiskClose();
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

