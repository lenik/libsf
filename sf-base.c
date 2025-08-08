#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "sf-base.h"

// Constants for file list parsing
char DIR_HEAD[20] = "/";
char FILE_HEAD[20] = ">";
char HEAD_SEPARATOR[20] = "=";
char ITEM_SEPARATOR[20] = "::";
int DIR_HEAD_LEN = 1;
int FILE_HEAD_LEN = 1;
int HEAD_SEPARATOR_LEN = 1;
int ITEM_SEPARATOR_LEN = 2;

char DIR_PREFIX[20] = "/=";
char FILE_PREFIX[20] = ">=";
int DIR_PREFIX_LEN = 2;
int FILE_PREFIX_LEN = 2;

// Global variables for options
int show_all = 0;  // -a option
int long_format = 0; // -l option
char password[256] = {0};
char drive_name[256] = {0};
int partition_number = 0; // Default partition number

int use_password = 0;
int use_specific_drive = 0;
int use_specific_partition = 0;

bool loadDefaultPassword() {
    char* home_dir = getenv("HOME");
    if (!home_dir) {
        return false;
    }
    
    char sfpass_path[256];
    snprintf(sfpass_path, sizeof(sfpass_path), "%s/.sfpass", home_dir);
    
    FILE* f = fopen(sfpass_path, "r");
    if (!f) {
        return false;
    }
    
    if (fgets(password, sizeof(password), f)) {
        // Remove trailing newline if present
        char* newline = strchr(password, '\n');
        if (newline) {
            *newline = '\0';
        }
    }
    
    fclose(f);
    return true;
}

bool loadDefaultDrive() {
    // Get drive count
    int count = SFDiskGetCount();
    if (count <= 0) {
        fprintf(stderr, "No drives available\n");
        return false;
    }
    
    // Get drive list
    char drives[128]; // Assuming max 32 drives with max 4 chars each
    int result = SFDiskGetDrives(drives, sizeof(drives));
    
    // Check if drive list is empty
    if (result <= 0) {
        fprintf(stderr, "Empty drive list\n");
        return false;
    }
    
    // Null terminate the drive list string
    drives[result] = '\0';
    
    // Copy the first drive
    strncpy(drive_name, drives, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    
    return true;
}

bool loadDefaultPartition() {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive_name, &list);
    if (err != 0) {
        fprintf(stderr, "Failed to get LUN info list, error %d: %s\n", err, getErrorName(err));
        return false;
    }

    int n = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < n; i++) {
        if (list.m_List[i].m_Size != 0) {
            partition_number = i;
            return true;
        }
    }
    return false;
}

bool loadDefaults() {
    if (!loadDefaultPassword()) {
        return false;
    }
    if (!use_specific_drive) {
        if (!loadDefaultDrive()) {
            return false;
        }
    }
    if (!use_specific_partition) {
        if (!loadDefaultPartition()) {
            return false;
        }
    }
    return true;
}

bool connect() {
    int error = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    if (error != 0) {
        fprintf(stderr, "Failed to set driver mode, error %d: %s\n", error, getErrorName(error));
        return false;
    }

    error = SFDiskOpen(drive_name, password);
    if (error != 0) {
        fprintf(stderr, "Failed to open drive, error %d: %s\n", error, getErrorName(error));
        return false;
    }

    return true;
}

bool disconnect() {
    int error = SFDiskClose();
    if (error != 0) {
        fprintf(stderr, "Failed to close drive, error %d: %s\n", error, getErrorName(error));
        return false;
    }
    return true;
}

void setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator) {
    int err = SFSetFileListSeparators(szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
    if (err != 0) {
        return;
    }

    strcpy(DIR_HEAD, szDirHead);
    strcpy(FILE_HEAD, szFileHead);
    strcpy(HEAD_SEPARATOR, szHeadNameSeparator);
    strcpy(ITEM_SEPARATOR, szItemSeparator);

    DIR_HEAD_LEN = strlen(szDirHead);
    FILE_HEAD_LEN = strlen(FILE_HEAD);
    HEAD_SEPARATOR_LEN = strlen(HEAD_SEPARATOR);
    ITEM_SEPARATOR_LEN = strlen(ITEM_SEPARATOR);

    strcpy(DIR_PREFIX, szDirHead);
    strcat(DIR_PREFIX, szHeadNameSeparator);
    strcpy(FILE_PREFIX, szFileHead);
    strcat(FILE_PREFIX, szHeadNameSeparator);

    DIR_PREFIX_LEN = strlen(DIR_PREFIX);
    FILE_PREFIX_LEN = strlen(FILE_PREFIX);
}

// Path manipulation functions
char* buildPartitionPath(const char* path) {
    static char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%d:%s", partition_number, path);
    return full_path;
}

char* buildPartitionPathWithDrive(const char* drive, int partition, const char* path) {
    static char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s:%d:%s", drive, partition, path);
    return full_path;
}

// Drive and partition management
int getAvailablePartitions(const char* drive, int* partitions, int max_partitions) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return 0;
    }

    int count = 0;
    int n = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < n && count < max_partitions; i++) {
        if (list.m_List[i].m_Size != 0) {
            partitions[count++] = i;
        }
    }
    return count;
}

bool isValidPartition(const char* drive, int partition) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return false;
    }

    if (partition < 0 || partition >= sizeof(list.m_List) / sizeof(list.m_List[0])) {
        return false;
    }

    return list.m_List[partition].m_Size != 0;
}

uint64_t getPartitionSize(const char* drive, int partition) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return 0;
    }

    if (partition < 0 || partition >= sizeof(list.m_List) / sizeof(list.m_List[0])) {
        return 0;
    }

    return list.m_List[partition].m_Size;
}

// File operations with partition prefix
int SFGetFileListWithPartition(const char* path, char* szList, unsigned int i_len) {
    char* full_path = buildPartitionPath(path);
    return SFGetFileList(full_path, szList, i_len);
}

int SFDeleteWithPartition(const char* szFileName) {
    char* full_path = buildPartitionPath(szFileName);
    return SFDelete(full_path);
}

int SFRenameWithPartition(const char* szOldName, const char* szNewName) {
    char* old_path = buildPartitionPath(szOldName);
    char* new_path = buildPartitionPath(szNewName);
    return SFRename(old_path, new_path);
}

uint32_t SFGetAttrExWithPartition(const char* szFileName) {
    char* full_path = buildPartitionPath(szFileName);
    return SFGetAttrEx(full_path);
}

// Utility functions
void setDrive(const char* drive) {
    strncpy(drive_name, drive, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    use_specific_drive = 1;
}

void setPartition(int partition) {
    partition_number = partition;
    use_specific_partition = 1;
}

void setPassword(const char* pwd) {
    strncpy(password, pwd, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    use_password = 1;
}

const char* getCurrentDrive() {
    return drive_name;
}

int getCurrentPartition() {
    return partition_number;
}

const char* getCurrentPassword() {
    return password;
}

// Error handling
void printError(const char* operation, int error_code) {
    fprintf(stderr, "%s failed with error %d: %s\n", operation, error_code, getErrorName(error_code));
}

bool checkError(int error_code, const char* operation) {
    if (error_code != 0) {
        printError(operation, error_code);
        return false;
    }
    return true;
}
