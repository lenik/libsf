#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <linux/limits.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include "sf-base.h"
#include "logging.h"
#include "string_list.h"
#include "wstring_list.h"
#include "wstring.h"

#define N_ATTEMPTS 10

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

// System variables
int io_slowdown = 0;  // Milliseconds to sleep between each block read/write

void sfx_setDrive(const char* drive) {
    strncpy(drive_name, drive, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    use_specific_drive = 1;
}

void sfx_setPartition(int partition) {
    partition_number = partition;
    use_specific_partition = 1;
}

void sfx_setPassword(const char* pwd) {
    strncpy(password, pwd, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    use_password = 1;
}

const char* sfx_getCurrentDrive() {
    return drive_name;
}

int sfx_getCurrentPartition() {
    return partition_number;
}

const char* sfx_getCurrentPassword() {
    return password;
}

bool sfx_loadDefaultPassword() {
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

bool sfx_loadDefaultDrive() {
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
    if (result >= (int)sizeof(drives)) {
        result = (int)sizeof(drives) - 1;
    }
    drives[result] = '\0';
    
    // Copy the first drive
    strncpy(drive_name, drives, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    
    return true;
}

bool sfx_loadDefaultPartition() {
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

bool sfx_loadDefaults() {
    if (!use_password) {
        if (!sfx_loadDefaultPassword()) {
            return false;
        }
    }
    if (!use_specific_drive) {
        if (!sfx_loadDefaultDrive()) {
            return false;
        }
    }
    if (!use_specific_partition) {
        if (!sfx_loadDefaultPartition()) {
            return false;
        }
    }
    return true;
}

bool sfx_start() {
    int error = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    if (error != 0) {
        fprintf(stderr, "Failed to set driver mode, error %d: %s\n", error, getErrorName(error));
        return false;
    }

    if (!sfx_loadDefaults()) {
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

bool sfx_stop() {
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
// int SFOpenW_rp(const uint16_t* localPath) {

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
int sfx_getAvailablePartitions(const char* drive, int* partitions, int max_partitions) {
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

int sfx_getPartitionCount(const char* drive) {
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

bool sfx_isValidPartition(const char* drive, int partition) {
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

uint64_t sfx_getPartitionSize(const char* drive, int type, int partition) {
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
        if (list.m_List[i].m_Type == (uint32_t)type)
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

// Wrapper for SFGetFileList with partition prefix
int32_t sfx_getFileList(const char *path, char *szFileList, uint32_t i_len) {
    char path_buf[PATH_MAX];
    char* full_path = toRealPath(path_buf, sizeof(path_buf), path);
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    loginfo_fmt("Getting file list for: %s", full_path);
    return SFGetFileList(full_path, szFileList, i_len);
}

string_list *sfx_readDir(const char* path, int *errorCode) {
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
    if (cc < (int)sizeof(buf)) {
        buf[cc] = '\0'; // Ensure null termination
        file_list = strdup(buf);
    } else {
        file_list = malloc(cc + 1);
        cc = SFGetFileList(full_path, file_list, cc);
        if (cc <= 0) {
            if (errorCode)
                *errorCode = SFGetLastError();
            free(file_list);
            return NULL;
        }
        file_list[cc] = '\0';
    }

    // Parse file_list into string_list
    // file_list content: <item> <sepStr> <item> ...
    // sepStr is not delimit char set, but a char-sequence used as item separator
    const char *pos = file_list;
    int item_count = 0;
    
    // First pass: count items
    while (*pos) {
        item_count++;
        const char *next = strstr(pos, ITEM_SEPARATOR);
        if (next) {
            pos = next + ITEM_SEPARATOR_LEN;
        } else {
            break;
        }
    }
    
    // Create string_list
    string_list *list = string_list_create(item_count);
    if (!list) {
        free(file_list);
        if (errorCode)
            *errorCode = -1; // Memory allocation error
        return NULL;
    }
    
    // Second pass: extract items
    pos = file_list;
    for (int i = 0; i < item_count; i++) {
        const char *next = strstr(pos, ITEM_SEPARATOR);
        size_t item_len;
        if (next) {
            item_len = next - pos;
        } else {
            item_len = strlen(pos);
        }
        
        list->items[i] = malloc(item_len + 1);
        if (!list->items[i]) {
            // Memory error - free what we have
            for (int j = 0; j < i; j++) {
                free(list->items[j]);
            }
            free(list->items);
            free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        
        strncpy(list->items[i], pos, item_len);
        list->items[i][item_len] = '\0';
        list->count++;
        
        if (next) {
            pos = next + ITEM_SEPARATOR_LEN;
        } else {
            break;
        }
    }
    
    free(file_list);
    return list;
}

// Legacy wrapper for Vala compatibility - returns old format string
// This function converts string_list back to the old "::" separated format
char* sfx_readDir_legacy(const char* path, int *count, int *errorCode) {
    string_list* list = sfx_readDir(path, errorCode);
    if (!list) {
        if (count) *count = 0;
        return NULL;
    }
    
    if (count) *count = (int)list->count;
    
    // Convert string_list to old format
    char* result = string_list_join(list, ITEM_SEPARATOR);
    string_list_free(list);
    return result;
}

int32_t sfx_getFileListW(const uint16_t* path, uint16_t* szFileList, uint32_t i_len) {
    uint16_t path_buf[PATH_MAX];
    uint16_t* full_path = toRealPathW(path_buf, sizeof(path_buf) / sizeof(uint16_t), path);
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    loginfo_fmt("Getting file list (wide) for path");
    return SFGetFileListW(full_path, szFileList, i_len);
}

wstring_list *sfx_readDirW(const uint16_t* path, int *errorCode) {
    uint16_t path_buf[PATH_MAX];
    uint16_t* full_path = toRealPathW(path_buf, sizeof(path_buf) / sizeof(uint16_t), path);
    
    // Convert separators to wide strings
    uint16_t dir_head_w[20];
    uint16_t file_head_w[20];
    uint16_t head_sep_w[20];
    uint16_t item_sep_w[20];
    wstring_from_ascii(DIR_HEAD, dir_head_w, sizeof(dir_head_w) / sizeof(uint16_t));
    wstring_from_ascii(FILE_HEAD, file_head_w, sizeof(file_head_w) / sizeof(uint16_t));
    wstring_from_ascii(HEAD_SEPARATOR, head_sep_w, sizeof(head_sep_w) / sizeof(uint16_t));
    wstring_from_ascii(ITEM_SEPARATOR, item_sep_w, sizeof(item_sep_w) / sizeof(uint16_t));
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    SFSetFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    loginfo_fmt("Getting file list (wide) for path");
    uint16_t buf[4096];
    int cc = SFGetFileListW(full_path, buf, sizeof(buf) / sizeof(uint16_t));
    if (cc <= 0) {
        if (errorCode)
            *errorCode = SFGetLastError();
        return NULL;
    }
    
    uint16_t *file_list;
    size_t buf_size = sizeof(buf) / sizeof(uint16_t);
    if (cc < (int)buf_size) {
        buf[cc] = 0; // Ensure null termination
        file_list = malloc((cc + 1) * sizeof(uint16_t));
        if (!file_list) {
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        for (int i = 0; i <= cc; i++) {
            file_list[i] = buf[i];
        }
    } else {
        file_list = malloc((cc + 1) * sizeof(uint16_t));
        if (!file_list) {
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        cc = SFGetFileListW(full_path, file_list, cc);
        if (cc <= 0) {
            if (errorCode)
                *errorCode = SFGetLastError();
            free(file_list);
            return NULL;
        }
        file_list[cc] = 0;
    }
    
    // Parse file_list into wstring_list
    // file_list content: <item> <sepStr> <item> ...
    const uint16_t *pos = file_list;
    int item_count = 0;
    
    // Calculate item separator length
    size_t item_sep_len = 0;
    while (item_sep_w[item_sep_len] != 0) item_sep_len++;
    
    // First pass: count items
    while (pos && pos[0] != 0) {
        item_count++;
        const uint16_t *next = wstring_strstr(pos, item_sep_w);
        if (next) {
            pos = next + item_sep_len;
        } else {
            break;
        }
    }
    
    // Create wstring_list
    wstring_list *list = wstring_list_create(item_count);
    if (!list) {
        free(file_list);
        if (errorCode)
            *errorCode = -1; // Memory allocation error
        return NULL;
    }
    
    // Second pass: extract items
    pos = file_list;
    for (int i = 0; i < item_count; i++) {
        const uint16_t *next = wstring_strstr(pos, item_sep_w);
        size_t item_len;
        if (next) {
            item_len = next - pos;
        } else {
            size_t len = 0;
            while (pos[len] != 0) len++;
            item_len = len;
        }
        
        uint16_t* item = malloc((item_len + 1) * sizeof(uint16_t));
        if (!item) {
            // Memory error - free what we have
            wstring_list_free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        
        for (size_t j = 0; j < item_len; j++) {
            item[j] = pos[j];
        }
        item[item_len] = 0;
        list->items[i] = item;
        list->count++;
        
        if (next) {
            pos = next + item_sep_len;
        } else {
            break;
        }
    }
    
    free(file_list);
    return list;
}

// Legacy wrapper for Vala compatibility - returns old format wide string
// This function converts wstring_list back to the old "::" separated format (wide)
uint16_t* sfx_readDirW_legacy(const uint16_t* path, int *count, int *errorCode) {
    wstring_list* list = sfx_readDirW(path, errorCode);
    if (!list) {
        if (count) *count = 0;
        return NULL;
    }
    
    if (count) *count = (int)list->count;
    
    // Convert ITEM_SEPARATOR to wide string
    uint16_t item_sep_w[20];
    wstring_from_ascii(ITEM_SEPARATOR, item_sep_w, sizeof(item_sep_w) / sizeof(uint16_t));
    
    // Convert wstring_list to old format
    uint16_t* result = wstring_list_join(list, item_sep_w);
    wstring_list_free(list);
    return result;
}

int sfx_delete(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFDelete(full_path);
}

int sfx_rename(const char* szOldName, const char* szNewName) {
    char old_path[PATH_MAX];
    char new_path[PATH_MAX];
    toRealPath(old_path, sizeof(old_path), szOldName);
    toRealPath(new_path, sizeof(new_path), szNewName);
    return SFRename(old_path, new_path);
}

uint32_t sfx_getAttrEx(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFGetAttrEx(full_path);
}

int64_t sfx_getSize(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);

    int fd = SFOpenReadOnly(full_path);
    if (!sfx_is_valid_fd(fd))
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

// Helper function to check if file descriptor is valid
// Return value: < -1000 or positive means success, 0 or -1 means failure
int sfx_is_valid_fd(int fd) {
    return (fd > 0 || fd < -1000);
}

int sfx_create(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFCreate(full_path);
}

int sfx_open(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFOpen(full_path);
}

int sfx_openReadOnly(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFOpenReadOnly(full_path);
}

int sfx_openW(const uint16_t* localPath) {
    uint16_t buf[PATH_MAX];
    uint16_t *full_path = toRealPathW(buf, sizeof(buf) / sizeof(uint16_t), localPath);
    return SFOpenW(full_path);
}

int sfx_close(int fd) {
    return SFClose(fd);
}

// Getter/setter functions for system variables
int sfx_get_io_slowdown(void) {
    return io_slowdown;
}

void sfx_set_io_slowdown(int ms) {
    io_slowdown = ms;
}

uint32_t sfx_read(int fd, uint8_t *buffer, uint32_t length) {
    uint32_t result = SFRead(fd, buffer, length);
    if (io_slowdown > 0 && result > 0) {
        usleep(io_slowdown * 1000);  // Convert milliseconds to microseconds
    }
    return result;
}

uint32_t sfx_write(int fd, uint8_t *buffer, uint32_t length) {
    uint32_t result = SFWrite(fd, buffer, length);
    if (io_slowdown > 0 && result > 0) {
        usleep(io_slowdown * 1000);  // Convert milliseconds to microseconds
    }
    return result;
}

size_t sfx_seek(int fd, ssize_t offset, int whence) {
    return SFSeek(fd, offset, whence);
}

uint32_t sfx_seek32(int fd, int32_t offset, int whence) {
    return SFSeek32(fd, offset, whence);
}

int64_t sfx_seek64(int fd, int64_t offset, int whence) {
    return SFSeek64(fd, offset, whence);
}

uint32_t sfx_getAttr(int fd) {
    return SFGetAttr(fd);
}

// Note: SFReadv may not be implemented in the library
// Uncomment when available:
// int sfx_readv(int fd, const struct iovec *iov, int iovcnt) {
//     return SFReadv(fd, iov, iovcnt);
// }

int sfx_setSize(int fd, int64_t size) {
    return SFSetSize(fd, size);
}

int sfx_getTime(int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time) {
    return SFGetTime(fd, create_time, modify_time, access_time);
}

int sfx_setTime(int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time) {
    return SFSetTime(fd, create_time, modify_time, access_time);
}

int sfx_findDirFile(const char* path, const char* file, char* filename) {
    char path_buf[PATH_MAX];
    char* full_path = toRealPath(path_buf, sizeof(path_buf), path);
    return SFFindDirFile(full_path, file, filename);
}

int sfx_openAsDir(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFOpenAsDir(full_path);
}

int sfx_getCapacity(const char* localPath, int64_t* total_size, int64_t* free_size) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFGetCapacity(full_path, total_size, free_size);
}

char *sfx_readHeader(const char* localPath, int bytes) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    
    int fd = SFOpenReadOnly(full_path);
    if (!sfx_is_valid_fd(fd)) {
        logwarn_fmt("Failed to open file for reading: %s (error code: %d, %s)", 
            full_path, fd, getErrorName(fd));
        return NULL;
    }
    
    char* buffer = malloc(bytes + 1);
    if (!buffer) {
        SFClose(fd);
        logerror("Failed to allocate memory for file header");
        return NULL;
    }
    
    int bytes_read = sfx_read(fd, (uint8_t*)buffer, bytes);
    SFClose(fd);
    
    if (bytes_read < 0) {
        free(buffer);
        logwarn_fmt("Failed to read file header: %s", full_path);
        return NULL;
    }
    
    buffer[bytes_read] = '\0'; // Null terminate
    return buffer;
}

int sfx_newDir(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFNewDir(full_path);
}

int sfx_removeDir(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    return SFRemoveDir(full_path);
}

int sfx_format(const char* localPath) {
    char buf[PATH_MAX];
    char* full_path = toRealPath(buf, sizeof(buf), localPath);
    fprintf(stderr, "SFFormat [%s]\n", full_path);
    int ret = SFFormat(full_path);
    fprintf(stderr, "Result = %d\n", ret);
    return ret;
}

// Temporary file/directory management
typedef struct TempItem {
    char* path;
    int is_dir;  // 1 for directory, 0 for file
    struct TempItem* next;
} TempItem;

static TempItem* temp_list = NULL;
static int cleanup_registered = 0;

// Generate random string for temp file name
static void generate_random_string(char* buf, size_t len) {
    const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    size_t charset_size = sizeof(charset) - 1;
    
    // Seed random number generator
    static int seeded = 0;
    if (!seeded) {
        srand((unsigned int)(time(NULL) ^ getpid()));
        seeded = 1;
    }
    
    for (size_t i = 0; i < len - 1; i++) {
        buf[i] = charset[rand() % charset_size];
    }
    buf[len - 1] = '\0';
}

// Ensure /tmp directory exists on SF storage
static bool ensure_tmp_dir(void) {
    // Check if /tmp exists
    uint32_t attr = sfx_getAttrEx("/tmp");
    if (attr == FILE_ATTR_INVALID) {
        // /tmp doesn't exist, create it
        int result = sfx_newDir("/tmp");
        if (result != 0) {
            logwarn_fmt("Failed to create /tmp directory on SF storage: %s", getErrorName(result));
            return false;
        } else {
            loginfo("Created /tmp directory on SF storage");
        }
    } else if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        logwarn("/tmp exists but is not a directory");
        return false;
    }
    return true;
}

// Add temp item to list
static void add_temp_item(const char* path, int is_dir) {
    TempItem* item = malloc(sizeof(TempItem));
    if (!item) {
        return;
    }
    
    item->path = strdup(path);
    if (!item->path) {
        free(item);
        return;
    }
    
    item->is_dir = is_dir;
    item->next = temp_list;
    temp_list = item;
}

// Cleanup all temporary files and directories
void sfx_cleanupTempFiles(void) {
    TempItem* current = temp_list;
    while (current) {
        TempItem* next = current->next;
        
        if (current->is_dir) {
            // Remove directory using sfx_removeDir
            int result = sfx_removeDir(current->path);
            if (result != 0) {
                logwarn_fmt("Failed to remove temp directory: %s (%s)", current->path, getErrorName(result));
            } else {
                loginfo_fmt("Removed temp directory: %s", current->path);
            }
        } else {
            // Remove file using sfx_delete
            int result = sfx_delete(current->path);
            if (result != 0) {
                logwarn_fmt("Failed to remove temp file: %s (%s)", current->path, getErrorName(result));
            } else {
                loginfo_fmt("Removed temp file: %s", current->path);
            }
        }
        
        free(current->path);
        free(current);
        current = next;
    }
    temp_list = NULL;
}

// Register cleanup handler (called once)
static void register_cleanup(void) {
    if (!cleanup_registered) {
        atexit(sfx_cleanupTempFiles);
        cleanup_registered = 1;
    }
}

// Create temporary file
char* sfx_createTempFile(const char* prefix, const char* suffix) {
    if (!prefix) {
        prefix = "/tmp/tmp-";
    }
    if (!suffix) {
        suffix = "";
    }
    
    if (!ensure_tmp_dir())
        return NULL;
    
    register_cleanup();
    
    // Generate random name and try to create file
    char path[PATH_MAX];
    size_t prefix_len = strlen(prefix);
    size_t suffix_len = strlen(suffix);
    const size_t random_len = 8;  // Length of random string
    
    if (prefix_len + random_len + suffix_len + 1 >= sizeof(path)) {
        fprintf(stderr, "Error: Template path too long\n");
        return NULL;
    }
    
    // Try up to some times to find a unique name
    for (int attempts = 0; attempts < N_ATTEMPTS; attempts++) {
        strcpy(path, prefix);
        
        // Generate random string
        char random_str[random_len + 1];
        generate_random_string(random_str, sizeof(random_str));
        strcat(path, random_str);
        strcat(path, suffix);
        
        // Check if file already exists
        uint32_t attr = sfx_getAttrEx(path);
        if (attr == FILE_ATTR_INVALID) {
            // File doesn't exist, try to create it
            int fd = sfx_create(path);
            if (sfx_is_valid_fd(fd)) {
                // Successfully created (fd > 0 or fd < -1000)
                sfx_close(fd);
                char* result_path = strdup(path);
                if (result_path) {
                    add_temp_item(result_path, 0);
                    loginfo_fmt("Created temp file: %s", result_path);
                }
                return result_path;
            } else {
                int error = SFGetLastError();
                logwarn_fmt("Failed to create temp file %s: %s", path, getErrorName(error));
            }
        }
        // If file exists, try again with different random name
    }
    
    fprintf(stderr, "Error: Failed to create temp file after 100 attempts\n");
    return NULL;
}

// Create temporary directory
char* sfx_createTempDir(const char* prefix, const char* suffix) {
    if (!prefix) {
        prefix = "/tmp/tmp-";
    }
    if (!suffix) {
        suffix = "";
    }
    
    if (!ensure_tmp_dir())
        return NULL;
    
    register_cleanup();
    
    // Generate random name and try to create directory
    char path[PATH_MAX];
    size_t prefix_len = strlen(prefix);
    size_t suffix_len = strlen(suffix);
    const size_t random_len = 8;  // Length of random string
    
    if (prefix_len + random_len + suffix_len + 1 >= sizeof(path)) {
        fprintf(stderr, "Error: Template path too long\n");
        return NULL;
    }
    
    // Try up to some times to find a unique name
    for (int attempts = 0; attempts < N_ATTEMPTS; attempts++) {
        strcpy(path, prefix);
        
        // Generate random string
        char random_str[random_len + 1];
        generate_random_string(random_str, sizeof(random_str));
        strcat(path, random_str);
        strcat(path, suffix);
        
        // Check if directory already exists
        uint32_t attr = sfx_getAttrEx(path);
        if (attr == FILE_ATTR_INVALID) {
            // Directory doesn't exist, try to create it
            int result = sfx_newDir(path);
            // Note: SFNewDir may use different convention than SFCreate (returns 0 on success)
            if (result == 0) {
                // Successfully created
                char* result_path = strdup(path);
                if (result_path) {
                    add_temp_item(result_path, 1);
                    loginfo_fmt("Created temp directory: %s", result_path);
                }
                return result_path;
            } else {
                logwarn_fmt("Failed to create temp directory %s: %s", path, getErrorName(result));
            }
        }
        // If directory exists, try again with different random name
    }
    
    fprintf(stderr, "Error: Failed to create temp directory after 100 attempts\n");
    return NULL;
}
