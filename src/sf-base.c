#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <linux/limits.h>
#include "sf-base.h"
#include "logging.h"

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
    char drives[256]; // Increased buffer size
    int result = SFDiskGetDrives(drives, sizeof(drives));
    
    // Check if drive list is empty
    if (result <= 0) {
        fprintf(stderr, "Empty drive list\n");
        return false;
    }
    
    // Ensure null termination within bounds
    if (result >= sizeof(drives)) {
        result = sizeof(drives) - 1;
    }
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

    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < list_size; i++) {
        if (list.m_List[i].m_Size != 0) {
            partition_number = i;
            return true;
        }
    }
    return false;
}

bool loadDefaults() {
    if (!use_password) {
        if (!loadDefaultPassword()) {
            return false;
        }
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

bool SFStart() {
    int error = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    if (error != 0) {
        fprintf(stderr, "Failed to set driver mode, error %d: %s\n", error, getErrorName(error));
        return false;
    }

    if (!loadDefaults()) {
        fprintf(stderr, "Failed to load defaults, error %d: %s\n", error, getErrorName(error));
        return false;
    }
    
    error = SFDiskOpen(drive_name, password);
    if (error != 0) {
        fprintf(stderr, "Failed to open drive \"%s\" with password \"%s\", error %d: %s\n",
            drive_name, password, error, getErrorName(error));
        return false;
    }
    loginfo("Drive opened successfully");

    return true;
}

bool SFStop() {
    int error = SFDiskClose();
    if (error != 0) {
        fprintf(stderr, "Failed to close drive, error %d: %s\n", error, getErrorName(error));
        return false;
    }
    loginfo("Drive closed successfully");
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
char* toRealPath(char *buf, int buf_size, const char* path) {
    const char *add_slash = "";
    if (*path != '/')
        add_slash = "/";
    snprintf(buf, buf_size, "%d:%s%s", partition_number, add_slash, path);
    return buf;
}
// int SFOpenWLocal(const uint16_t* localPath) {

uint16_t* toRealPathW(uint16_t *buf, int buf_len, const uint16_t* path) {
    uint16_t *ptr = buf;
    *ptr++ = '0' + partition_number;
    *ptr++ = ':';
    *ptr++ = '/';
    if (*path == '/')
        path++;
    int used = 4;
    while (used < buf_len) {
        if (*path == 0) break;
        *ptr++ = *path++;
    }
    *ptr++ = 0;
    return buf;
}

char* toQPath(char *buf, int buf_size, const char* drive, int partition, const char* path) {
    const char *add_slash = "";
    if (*path != '/')
        add_slash = "/";
    snprintf(buf, buf_size, "%s:%d:%s%s", drive, partition, add_slash, path);
    return buf;
}

// Drive and partition management
int getAvailablePartitions(const char* drive, int* partitions, int max_partitions) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return 0;
    }

    int count = 0;
    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < list_size && count < max_partitions; i++) {
        if (list.m_List[i].m_Size != 0) {
            partitions[count++] = i;
        }
    }
    return count;
}

int getPartitionCount(const char* drive) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return 0;
    }

    int count = 0;
    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < list_size; i++) {
        if (list.m_List[i].m_Size != 0) {
            count++;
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

    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    if (partition < 0 || partition >= list_size) {
        return false;
    }

    return list.m_List[partition].m_Size != 0;
}

uint64_t getPartitionSize(const char* drive, int type, int partition) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(drive, &list);
    if (err != 0) {
        return 0;
    }

    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    if (partition < 0 || partition >= list_size) {
        return 0;
    }

    int real_partition = -1;
    int type_index = -1;
    for (int i = 0; i < list_size; i++) {
        if (list.m_List[i].m_Type == type)
            type_index++;
        if (type_index == partition) {
            real_partition = i;
            break;
        }
    }
    if (real_partition == -1) {
        return 0;
    }
    
    struct TFSLUNInfo *info = & list.m_List[real_partition];
    
    // fprintf(stderr, "drive = %s\n", drive);
    // fprintf(stderr, "partition = %d\n", partition);
    // fprintf(stderr, "DevLUN = %d\n", info->m_DevLUN);
    // fprintf(stderr, "SysLUN = %d\n", info->m_SysLUN);
    // fprintf(stderr, "Type = %d\n", info->m_Type);
    // fprintf(stderr, "Path = %s\n", info->m_Path);
    // fprintf(stderr, "PermReadOnly = %d\n", info->m_PermReadOnly);
    // fprintf(stderr, "TempReadOnly = %d\n", info->m_TempReadOnly);
    // fprintf(stderr, "Size = %llu\n", info->m_Size);
    // fprintf(stderr, "BuiltInSize = %llu\n", info->m_BuiltInSize);
    return info->m_Size;
}

// File operations with partition prefix
char *SFGetFileListLocal(const char* path, int *count, int *errorCode) {
    char path_buf[PATH_MAX];
    // Use the correct local buffer size when building the full path
    char* full_path = toRealPath(path_buf, sizeof(path_buf), path);

    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    loginfo_fmt("Getting file list for: %s", full_path);
    char buf[4096];
    int cc = SFGetFileList(full_path, buf, sizeof(buf));
    if (cc <= 0) {
        if (errorCode)
            *errorCode = SFGetLastError();
        return NULL;
    }

    char *file_list;
    if (cc < sizeof(buf)) {
        buf[cc] = '\0'; // Ensure null termination
        file_list = strdup(buf);
    } else {
        file_list = malloc(cc);
        cc = SFGetFileList(full_path, file_list, cc);
        if (cc <= 0) {
            if (errorCode)
                *errorCode = SFGetLastError();
            free(file_list);
            return NULL;
        }
    }

    if (count) {
        // file_list content: <item> <sepStr> <item> ...
        // sepStr is not delimit char set, but a char-sequence used as item separator
        const char *pos = file_list;
        int n = 0;
        while (*pos) {
            n++;
            const char *next = strstr(pos, ITEM_SEPARATOR);
            if (next) {
                pos = next + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
        *count = n;
    }
    return file_list;
}


// // File operations with partition prefix
// char *SFGetFileListExLocal(const char* path, int *count, int *errorCode) {
//     char path_buf[PATH_MAX];
//     // Use the correct local buffer size when building the full path
//     char* full_path = toRealPath(path_buf, sizeof(path_buf), path);

//     loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
//         DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
//     SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
//     loginfo_fmt("Getting file list for: %s", full_path);
//     char *file_list = NULL;
//     int buf_size = 0;
//     int cc = SFGetFileListEx(full_path, &file_list, &buf_size);
//     if (cc <= 0) {
//         if (errorCode)
//             *errorCode = SFGetLastError();
//         return NULL;
//     }

//     if (count) {
//         // file_list content: <item> <sepStr> <item> ...
//         // sepStr is not delimit char set, but a char-sequence used as item separator
//         char *pos = file_list;
//         int n = 0;
//         while (*pos) {
//             n++;
//             const char *next = strstr(pos, ITEM_SEPARATOR);
//             if (next) {
//                 pos = next + ITEM_SEPARATOR_LEN;
//             } else {
//                 break;
//             }
//         }
//         *count = n;
//     }
//     return file_list;
// }

int SFDeleteLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFDelete(full_path);
}

int SFRenameLocal(const char* szOldName, const char* szNewName) {
    char old_path[PATH_MAX];
    char new_path[PATH_MAX];
    toRealPath(old_path, sizeof(old_path), szOldName);
    toRealPath(new_path, sizeof(new_path), szNewName);
    return SFRename(old_path, new_path);
}

uint32_t SFGetAttrExLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFGetAttrEx(full_path);
}

int64_t SFGetSizeLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);

    int fd = SFOpenReadOnly(full_path);
    if (fd == -1)
        return 0;
    int64_t size = 0;
    size = SFGetSize(fd);
    SFClose(fd);
    return size;
}

// Error handling
void printError(const char* operation, int error_code) {
    const char *error_text = getErrorName(error_code);
    logerror_fmt("Error: %s failed with error %d: %s",
        operation, error_code, error_text);
    // fprintf(stderr, "%s failed with error %d: %s\n", 
    //     operation, error_code, error_text);
}

bool checkError(int error_code, const char* operation) {
    if (error_code != 0) {
        printError(operation, error_code);
        return false;
    }
    return true;
}

int SFCreateLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFCreate(full_path);
}

int SFOpenLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFOpen(full_path);
}

int SFOpenReadOnlyLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFOpenReadOnly(full_path);
}

int SFOpenWLocal(const uint16_t* localPath) {
    uint16_t buf[PATH_MAX];
    uint16_t *full_path = toRealPathW(buf, sizeof(buf) / sizeof(uint16_t), localPath);
    return SFOpenW(full_path);
}

char *SFReadFileHeader(const char* localPath, int bytes) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    
    int fd = SFOpenReadOnly(full_path);
    if (fd == -1) {
        logwarn_fmt("Failed to open file for reading: %s", full_path);
        return NULL;
    }
    
    char* buffer = malloc(bytes + 1);
    if (!buffer) {
        SFClose(fd);
        logerror("Failed to allocate memory for file header");
        return NULL;
    }
    
    int bytes_read = SFRead(fd, (uint8_t*)buffer, bytes);
    SFClose(fd);
    
    if (bytes_read < 0) {
        free(buffer);
        logwarn_fmt("Failed to read file header: %s", full_path);
        return NULL;
    }
    
    buffer[bytes_read] = '\0'; // Null terminate
    return buffer;
}

int SFNewDirLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFNewDir(full_path);
}

int SFRemoveDirLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFRemoveDir(full_path);
}

int SFFormatLocal(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    fprintf(stderr, "SFFormat [%s]\n", full_path);
    int ret = SFFormat(full_path);
    fprintf(stderr, "Result = %d\n", ret);
    return ret;
}
