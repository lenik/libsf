#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>
#include "sf-api.h"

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
                    int err = SFGetCapacity(root_path, &total, &free);
                    if (err == 0) {
                        int64_t used = total - free;
                        int use_percent = total > 0 ? (int)((used * 100) / total) : 0;
                        printf("%-10s %-8s %-15lld %-15lld %-15lld %d%%\n",
                               drive, "CDROM",
                               (long long)(total / (1024 * 1024)),
                               (long long)(used / (1024 * 1024)),
                               (long long)(free / (1024 * 1024)),
                               use_percent);
                    }
                } else {
                    // Non-CDROM: use sequential partition number
                    snprintf(root_path, sizeof(root_path), "%d:/", non_cdrom_seq);
                    int err = SFGetCapacity(root_path, &total, &free);
                    if (err == 0) {
                        int64_t used = total - free;
                        int use_percent = total > 0 ? (int)((used * 100) / total) : 0;
                        printf("%-10s %-8d %-15lld %-15lld %-15lld %d%%\n",
                               drive, non_cdrom_seq,
                               (long long)(total / (1024 * 1024)),
                               (long long)(used / (1024 * 1024)),
                               (long long)(free / (1024 * 1024)),
                               use_percent);
                    }
                    non_cdrom_seq++;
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

