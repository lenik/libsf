#include "sf-base.h"

#include "sf-api.h"

#include <bas/base/wstring.h>
#include <bas/io/fileent_list.h>
#include <bas/io/wfileent_list.h>
#include <bas/log/uselog.h>

#include <linux/limits.h>

#include <sys/time.h>

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define N_ATTEMPTS 10

// `strlcpy`/`strlcat` are BSD extensions and may not exist on all target systems.
// Provide local, portable equivalents to keep the SDK linkable on uos1.
static size_t my_strnlen(const char *s, size_t maxlen) {
    size_t i;
    for (i = 0; i < maxlen; i++) {
        if (s[i] == '\0') {
            return i;
        }
    }
    return i;  // not found within maxlen
}

static size_t my_strlcpy(char *dst, const char *src, size_t dstsize) {
    size_t srclen = strlen(src);
    if (dstsize == 0) {
        return srclen;
    }

    size_t copylen = (srclen >= dstsize) ? (dstsize - 1) : srclen;
    if (copylen > 0) {
        memcpy(dst, src, copylen);
    }
    dst[copylen] = '\0';
    return srclen;
}

static size_t my_strlcat(char *dst, const char *src, size_t dstsize) {
    size_t srclen = strlen(src);
    if (dstsize == 0) {
        return srclen;
    }

    size_t dstlen = my_strnlen(dst, dstsize);
    if (dstlen == dstsize) {
        // Destination was not null-terminated within dstsize.
        return dstsize + srclen;
    }

    size_t copylen = dstsize - dstlen - 1;
    if (copylen > srclen) {
        copylen = srclen;
    }

    if (copylen > 0) {
        memcpy(dst + dstlen, src, copylen);
    }
    dst[dstlen + copylen] = '\0';
    return dstlen + srclen;
}

// System variables
int io_slowdown = 0;  // Milliseconds to sleep between each block read/write

static const drive_config *config_in_use = NULL;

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

void drive_config_init_separators(drive_config *config, 
                                  const char *dirHead, 
                                  const char *fileHead, 
                                  const char *headSeparator, 
                                  const char *itemSeparator) {
    my_strlcpy(config->dir_head, dirHead, sizeof(config->dir_head));
    my_strlcpy(config->file_head, fileHead, sizeof(config->file_head));
    my_strlcpy(config->head_separator, headSeparator, sizeof(config->head_separator));
    my_strlcpy(config->item_separator, itemSeparator, sizeof(config->item_separator));
    config->dir_head_len = strlen(config->dir_head);
    config->file_head_len = strlen(config->file_head);
    config->head_separator_len = strlen(config->head_separator);
    config->item_separator_len = strlen(config->item_separator);
    my_strlcpy(config->dir_prefix, dirHead, sizeof(config->dir_prefix));
    my_strlcat(config->dir_prefix, headSeparator, sizeof(config->dir_prefix));
    my_strlcpy(config->file_prefix, fileHead, sizeof(config->file_prefix));
    my_strlcat(config->file_prefix, headSeparator, sizeof(config->file_prefix));
    config->dir_prefix_len = strlen(config->dir_prefix);
    config->file_prefix_len = strlen(config->file_prefix);

    wstring_from_ascii(config->dir_head, config->dir_head_w, config->dir_head_len);
    wstring_from_ascii(config->file_head, config->file_head_w, config->file_head_len);
    wstring_from_ascii(config->head_separator, config->head_separator_w, config->head_separator_len);
    wstring_from_ascii(config->item_separator, config->item_separator_w, config->item_separator_len);
    wstring_from_ascii(config->dir_prefix, config->dir_prefix_w, config->dir_prefix_len);
    wstring_from_ascii(config->file_prefix, config->file_prefix_w, config->file_prefix_len);
}

void drive_config_init(drive_config *config, 
                       const char *userName, 
                       const char *password, 
                       const char *drive, 
                       int partition) {
    drive_config_init_separators(config, "/", ">", "=", "::");
    config->user_name[0] = '\0';
    config->password[0] = '\0';
    config->drive[0] = '\0';
    config->partition = 0;
    config->user_name_specified = false;
    config->password_specified = false;
    config->drive_specified = false;
    config->partition_specified = false;
    if (userName) {
        my_strlcpy(config->user_name, userName, sizeof(config->user_name));
        config->user_name_specified = true;
    }
    if (password) {
        my_strlcpy(config->password, password, sizeof(config->password));
        config->password_specified = true;
    }
    if (drive) {
        my_strlcpy(config->drive, drive, sizeof(config->drive));
        config->drive_specified = true;
    }
    if (partition != -1) {
        config->partition = partition;
        config->partition_specified = true;
    }
    
    // Initialize workdir to root
    strncpy(config->workdir, "/", sizeof(config->workdir) - 1);
    config->workdir[sizeof(config->workdir) - 1] = '\0';
}

drive_config * drive_config_new(const char *userName, const char *password, const char *drive, int partition) {
    drive_config *config = malloc(sizeof(drive_config));
    memset(config, 0, sizeof(drive_config));
    drive_config_init(config, userName, password, drive, partition);
    return config;
}

drive_config *drive_config_dup(const drive_config *src, const char *drive, int partition) {
    drive_config *config = malloc(sizeof(drive_config));
    memcpy(config, src, sizeof(drive_config));
    if (drive) {
        drive_config_drive(config, drive);
    }
    if (partition >= 0) {
        drive_config_partition(config, partition);
    }
    return config;
}

void drive_config_destroy(drive_config *config) {
    if (config) {
        free(config);
    }
}

const char* drive_config_get_drive(const drive_config *config) {
    return config ? config->drive : NULL;
}

int drive_config_get_partition(const drive_config *config) {
    return config ? config->partition : -1;
}

const char* drive_config_get_user_name(const drive_config *config) {
    return config ? config->user_name : NULL;
}

const char* drive_config_get_password(const drive_config *config) {
    return config ? config->password : NULL;
}

const char* drive_config_get_workdir(const drive_config *config) {
    return config ? config->workdir : NULL;
}

void drive_config_drive(drive_config *config, const char* drive) {
    if (!config) {
        return;
    }
    if (drive) {
        my_strlcpy(config->drive, drive, sizeof(config->drive));
        config->drive_specified = 1;
    } else {
        config->drive[0] = '\0';
        config->drive_specified = 0;
    }
}

void drive_config_partition(drive_config *config, int partition) {
    if (!config) {
        return;
    }
    config->partition = partition;
    config->partition_specified = (partition >= 0);
}

void drive_config_user_name(drive_config *config, const char* user_name) {
    if (!config) {
        return;
    }
    if (user_name) {
        my_strlcpy(config->user_name, user_name, sizeof(config->user_name));
        config->user_name_specified = true;
    } else {
        config->user_name[0] = '\0';
        config->user_name_specified = false;
    }
}

void drive_config_password(drive_config *config, const char* pwd) {
    if (!config) {
        return;
    }
    if (pwd) {
        my_strlcpy(config->password, pwd, sizeof(config->password));
        config->password_specified = true;
    } else {
        config->password[0] = '\0';
        config->password_specified = false;
    }
}

void drive_config_workdir(drive_config *config, const char* workdir) {
    if (!config) {
        return;
    }
    if (workdir) {
        my_strlcpy(config->workdir, workdir, sizeof(config->workdir));
        config->workdir_specified = true;
    } else {
        config->workdir[0] = '\0';
        config->workdir_specified = false;
    }
}

bool drive_config_is_active(const drive_config *config) {
    return config == config_in_use;
}

bool drive_config_is_user_name_specified(const drive_config *config) {
    return config ? config->user_name_specified : false;
}

bool drive_config_is_password_specified(const drive_config *config) {
    return config ? config->password_specified : false;
}

bool drive_config_is_workdir_specified(const drive_config *config) {
    return config ? config->workdir_specified : false;
}

bool drive_config_is_drive_specified(const drive_config *config) {
    return config ? config->drive_specified : false;
}

bool drive_config_is_partition_specified(const drive_config *config) {
    return config ? config->partition_specified : false;
}

bool drive_config_loadDefaultPassword(drive_config *config) {
    assert(config);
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
    
    if (fgets(config->password, sizeof(config->password), f)) {
        // Remove trailing newline if present
        char* newline = strchr(config->password, '\n');
        if (newline) {
            *newline = '\0';
        }
    }
    
    fclose(f);
    return true;
}

bool drive_config_loadDefaultDrive(drive_config *config) {
    // Get drive count
    int count = SFDiskGetCount();
    if (count <= 0) {
        fprintf(stderr, "No drives available\n");
        return false;
    }
    
    // Get drive list
    char drives[256]; // Increased buffer size
    int num_drive = SFDiskGetDrives(drives, sizeof(drives));
    
    // Check if drive list is empty
    if (num_drive <= 0) {
        fprintf(stderr, "Empty drive list\n");
        return false;
    }
    
    // Ensure null termination within bounds
    if (num_drive >= (int)sizeof(drives)) {
        num_drive = (int)sizeof(drives) - 1;
    }
    drives[num_drive] = '\0';
    
    // Copy the first drive
    config->drive[0] = drives[0];
    config->drive[1] = '\0';
    
    return true;
}

bool drive_config_loadDefaultPartition(drive_config *config) {
    struct TFSLUNInfoList list;
    int err = SFDiskGetLUNInfoList(config->drive, &list);
    if (err != 0) {
        fprintf(stderr, "Failed to get LUN info list, error %d: %s\n", err, getErrorName(err));
        return false;
    }

    int list_size = sizeof(list.m_List) / sizeof(list.m_List[0]);
    for (int i = 0; i < list_size; i++) {
        if (list.m_List[i].m_Size != 0) {
            config->partition = i;
            return true;
        }
    }
    return false;
}

bool drive_config_loadDefaults(drive_config *config) {
    if (!config->password_specified) {
        if (!drive_config_loadDefaultPassword(config)) {
            return false;
        }
    }
    if (!config->drive_specified) {
        if (!drive_config_loadDefaultDrive(config)) {
            return false;
        }
    }
    if (!config->partition_specified) {
        if (!drive_config_loadDefaultPartition(config)) {
            return false;
        }
    }
    return true;
}

const drive_config *sfx_get_config() {
    return config_in_use;
}

bool sfx_use(const drive_config *config) {
    if (config == config_in_use) {
        return true;
    }
    if (config_in_use) {
        // stop the previous config
        sfx_stop(config_in_use);
    }
    if (config) {
        if (!sfx_start(config)) {
            if (config_in_use) {
                logwarn("Failed to start new config, using previous config");
                sfx_start(config_in_use);
            } else {
                logerror("Failed to start new config, no previous config");
            }
            return false;
        }
    }
    config_in_use = config;
    return true;
}

drive_config *sfx_init() {
    int error = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    if (error != 0) {
        fprintf(stderr, "Failed to set driver mode, error %d: %s\n", error, getErrorName(error));
        return NULL;
    }

    drive_config *config = drive_config_new(NULL, NULL, NULL, 0);

    if (!drive_config_loadDefaults(config)) {
        fprintf(stderr, "Failed to load defaults, error %d: %s\n", error, getErrorName(error));
        free(config);
        return NULL;
    }

    return config;
}

bool sfx_start(const drive_config *config) {
    int error = SFDiskOpen(config->drive, config->password);
    if (error != 0) {
        fprintf(stderr, "Failed to open drive \"%s\" with password \"%s\", error %d: %s\n",
            config->drive, config->password, error, getErrorName(error));
        return false;
    }
    loginfo("Drive opened successfully");

    return true;
}

bool sfx_stop(const drive_config *config) {
    int error = SFDiskClose();
    if (error != 0) {
        fprintf(stderr, "Failed to close drive, error %d: %s\n", error, getErrorName(error));
        return false;
    }
    loginfo("Drive closed successfully");
    return true;
}

void sfx_setFileListSeparators(drive_config *config, const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator) {
    int err = SFSetFileListSeparators(szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
    if (err != 0) {
        return;
    }
    drive_config_init_separators(config, szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
}

// Path manipulation functions
char* sfx_toRealPath(const drive_config *config, char *buf, int buf_size, const char* path) {
    const char *add_slash = "";
    if (*path != '/')
        add_slash = "/";
    snprintf(buf, buf_size, "%d:%s%s", config->partition, add_slash, path);
    return buf;
}
// int SFOpenW_rp(const uint16_t* localPath) {

uint16_t* sfx_toRealPathW(const drive_config *config, uint16_t *buf, int buf_len, const uint16_t* path) {
    uint16_t *ptr = buf;
    *ptr++ = '0' + config->partition;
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
int32_t sfx_getFileList(const drive_config *config, const char *path, char *szFileList, uint32_t i_len) {
    char path_buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, path_buf, sizeof(path_buf), path);
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        config->dir_head, config->file_head, config->head_separator, config->item_separator);
    SFSetFileListSeparators(config->dir_head, 
        config->file_head, 
        config->head_separator, 
        config->item_separator);
    
    loginfo_fmt("Getting file list for: %s", full_path);
    return SFGetFileList(full_path, szFileList, i_len);
}

fileent_list *sfx_readDir(const drive_config *config, const char* path, int *errorCode) {
    char path_buf[MAX_PATH];
    // Use the correct local buffer size when building the full path
    char* full_path = sfx_toRealPath(config, path_buf, sizeof(path_buf), path);

    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        config->dir_head, config->file_head, config->head_separator, config->item_separator);
    SFSetFileListSeparators(config->dir_head, config->file_head, config->head_separator, config->item_separator);
    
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

    // Parse file_list into fileent_list
    // file_list content: <item> <sepStr> <item> ...
    // Items start with DIR_PREFIX ("/=") for directories or FILE_PREFIX (">=") for files
    const char *pos = file_list;
    int item_count = 0;
    
    // First pass: count items
    while (*pos) {
        item_count++;
        const char *next = strstr(pos, config->item_separator);
        if (next) {
            pos = next + config->item_separator_len;
        } else {
            break;
        }
    }
    
    // Create fileent_list
    fileent_list *list = fileent_list_create(item_count);
    if (!list) {
        free(file_list);
        if (errorCode)
            *errorCode = -1; // Memory allocation error
        return NULL;
    }
    
    // Second pass: extract items and determine if they're directories or files
    pos = file_list;
    for (int i = 0; i < item_count; i++) {
        const char *next = strstr(pos, config->item_separator);
        size_t item_len;
        if (next) {
            item_len = next - pos;
        } else {
            item_len = strlen(pos);
        }
        
        // Check if it's a directory or file based on prefix
        bool is_dir = false;
        const char *name_start = pos;
        size_t name_len = item_len;
        
        if (item_len >= (size_t)config->dir_prefix_len && 
            strncmp(pos, config->dir_prefix, config->dir_prefix_len) == 0) {
            // Directory: skip the DIR_PREFIX
            is_dir = true;
            name_start = pos + config->dir_prefix_len;
            name_len = item_len - config->dir_prefix_len;
        } else if (item_len >= (size_t)config->file_prefix_len && 
                   strncmp(pos, config->file_prefix, config->file_prefix_len) == 0) {
            // File: skip the FILE_PREFIX
            is_dir = false;
            name_start = pos + config->file_prefix_len;
            name_len = item_len - config->file_prefix_len;
        }
        // If neither prefix matches, treat as file (backward compatibility)
        
        // Extract the name
        char *name = malloc(name_len + 1);
        if (!name) {
            // Memory error - free what we have
            fileent_list_free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        
        strncpy(name, name_start, name_len);
        name[name_len] = '\0';
        
        // Add to list
        if (!fileent_list_append(list, name, is_dir)) {
            free(name);
            fileent_list_free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        free(name);  // fileent_list_append duplicates the string
        
        if (next) {
            pos = next + config->item_separator_len;
        } else {
            break;
        }
    }
    
    free(file_list);
    return list;
}

// Legacy wrapper for Vala compatibility - returns old format string
// This function converts fileent_list back to the old "::" separated format
char* sfx_readDir_legacy(const drive_config *config, const char* path, int *count, int *errorCode) {
    fileent_list* list = sfx_readDir(config, path, errorCode);
    if (!list) {
        if (count) *count = 0;
        return NULL;
    }
    
    if (count) *count = (int)list->count;
    
    // Convert fileent_list to old format (with prefixes)
    // Calculate total length needed
    size_t total_len = 0;
    for (size_t i = 0; i < list->count; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (ent && ent->name) {
            total_len += strlen(ent->name);
            total_len += ent->is_dir ? config->dir_prefix_len : config->file_prefix_len;
        }
    }
    total_len += strlen(config->item_separator) * (list->count > 0 ? list->count - 1 : 0);
    total_len += 1;  // null terminator
    
    char* result = malloc(total_len);
    if (!result) {
        fileent_list_free(list);
        return NULL;
    }
    
    result[0] = '\0';
    for (size_t i = 0; i < list->count; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (ent && ent->name) {
            if (i > 0) {
                strcat(result, config->item_separator);
            }
            // Add prefix based on is_dir
            if (ent->is_dir) {
                strcat(result, config->dir_prefix);
            } else {
                strcat(result, config->file_prefix);
            }
            strcat(result, ent->name);
        }
    }
    
    fileent_list_free(list);
    return result;
}

int32_t sfx_getFileListW(const drive_config *config, const uint16_t* path, uint16_t* szFileList, uint32_t i_len) {
    uint16_t path_buf[MAX_PATH];
    uint16_t* full_path = sfx_toRealPathW(config, path_buf, sizeof(path_buf) / sizeof(uint16_t), path);
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        config->dir_head, config->file_head, config->head_separator, config->item_separator);
    SFSetFileListSeparators(config->dir_head, config->file_head, config->head_separator, config->item_separator);
    
    loginfo_fmt("Getting file list (wide) for path");
    return SFGetFileListW(full_path, szFileList, i_len);
}

wfileent_list *sfx_readDirW(const drive_config *config, const uint16_t* path, int *errorCode) {
    uint16_t path_buf[MAX_PATH];
    uint16_t* full_path = sfx_toRealPathW(config, path_buf, sizeof(path_buf) / sizeof(uint16_t), path);
    
    loginfo_fmt("Set separators: dir=%s, file=%s, head=%s, item=%s", 
        config->dir_head, config->file_head, config->head_separator, config->item_separator);
    SFSetFileListSeparators(config->dir_head, config->file_head, config->head_separator, config->item_separator);
    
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
    
    // Parse file_list into wfileent_list
    // file_list content: <item> <sepStr> <item> ...
    // Items start with DIR_PREFIX ("/=") for directories or FILE_PREFIX (">=") for files
    const uint16_t *pos = file_list;
    int item_count = 0;
    
    // Calculate item separator length
    size_t item_sep_len = 0;
    while (config->item_separator_w[item_sep_len] != 0) item_sep_len++;
    
    // Calculate prefix lengths
    size_t dir_prefix_len = 0;
    while (config->dir_prefix_w[dir_prefix_len] != 0) dir_prefix_len++;
    size_t file_prefix_len = 0;
    while (config->file_prefix_w[file_prefix_len] != 0) file_prefix_len++;
    
    // First pass: count items
    while (pos && pos[0] != 0) {
        item_count++;
        const uint16_t *next = wstring_strstr(pos, config->item_separator_w);
        if (next) {
            pos = next + item_sep_len;
        } else {
            break;
        }
    }
    
    // Create wfileent_list
    wfileent_list *list = wfileent_list_create(item_count);
    if (!list) {
        free(file_list);
        if (errorCode)
            *errorCode = -1; // Memory allocation error
        return NULL;
    }
    
    // Second pass: extract items and determine if they're directories or files
    pos = file_list;
    for (int i = 0; i < item_count; i++) {
        const uint16_t *next = wstring_strstr(pos, config->item_separator_w);
        size_t item_len;
        if (next) {
            item_len = next - pos;
        } else {
            size_t len = 0;
            while (pos[len] != 0) len++;
            item_len = len;
        }
        
        // Check if it's a directory or file based on prefix
        bool is_dir = false;
        const uint16_t *name_start = pos;
        size_t name_len = item_len;
        
        // Check directory prefix match
        if (item_len >= dir_prefix_len) {
            int prefix_match = 1;
            for (size_t j = 0; j < dir_prefix_len; j++) {
                if (pos[j] != config->dir_prefix_w[j]) {
                    prefix_match = 0;
                    break;
                }
            }
            if (prefix_match) {
                // Directory: skip the DIR_PREFIX
                is_dir = true;
                name_start = pos + dir_prefix_len;
                name_len = item_len - dir_prefix_len;
            }
        }
        
        // Check file prefix match if not already identified as directory
        if (!is_dir && item_len >= file_prefix_len) {
            int prefix_match = 1;
            for (size_t j = 0; j < file_prefix_len; j++) {
                if (pos[j] != config->file_prefix_w[j]) {
                    prefix_match = 0;
                    break;
                }
            }
            if (prefix_match) {
                // File: skip the FILE_PREFIX
                is_dir = false;
                name_start = pos + file_prefix_len;
                name_len = item_len - file_prefix_len;
            }
        }
        // If neither prefix matches, treat as file (backward compatibility)
        
        // Extract the name
        uint16_t *name = malloc((name_len + 1) * sizeof(uint16_t));
        if (!name) {
            // Memory error - free what we have
            wfileent_list_free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        
        for (size_t j = 0; j < name_len; j++) {
            name[j] = name_start[j];
        }
        name[name_len] = 0;
        
        // Add to list
        if (!wfileent_list_append(list, name, is_dir)) {
            free(name);
            wfileent_list_free(list);
            free(file_list);
            if (errorCode)
                *errorCode = -1;
            return NULL;
        }
        free(name);  // wfileent_list_append duplicates the string
        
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
// This function converts wfileent_list back to the old "::" separated format (wide)
uint16_t* sfx_readDirW_legacy(const drive_config *config, const uint16_t* path, int *count, int *errorCode) {
    wfileent_list* list = sfx_readDirW(config, path, errorCode);
    if (!list) {
        if (count) *count = 0;
        return NULL;
    }
    
    if (count) *count = (int)list->count;
    
    // Calculate total length needed
    size_t total_len = 0;
    for (size_t i = 0; i < list->count; i++) {
        const wfileent* ent = wfileent_list_get(list, i);
        if (ent && ent->name) {
            size_t name_len = wstring_len(ent->name);
            total_len += name_len;
            total_len += ent->is_dir ? wstring_len(config->dir_prefix_w) : wstring_len(config->file_prefix_w);
        }
    }
    total_len += wstring_len(config->item_separator_w) * (list->count > 0 ? list->count - 1 : 0);
    total_len += 1;  // null terminator
    
    uint16_t* result = malloc(total_len * sizeof(uint16_t));
    if (!result) {
        wfileent_list_free(list);
        return NULL;
    }
    
    result[0] = 0;
    for (size_t i = 0; i < list->count; i++) {
        const wfileent* ent = wfileent_list_get(list, i);
        if (ent && ent->name) {
            if (i > 0) {
                // Append separator
                size_t sep_len = wstring_len(config->item_separator_w);
                size_t current_len = wstring_len(result);
                for (size_t j = 0; j < sep_len; j++) {
                    result[current_len + j] = config->item_separator_w[j];
                }
                result[current_len + sep_len] = 0;
            }
            // Add prefix based on is_dir
            size_t current_len = wstring_len(result);
            if (ent->is_dir) {
                size_t prefix_len = wstring_len(config->dir_prefix_w);
                for (size_t j = 0; j < prefix_len; j++) {
                    result[current_len + j] = config->dir_prefix_w[j];
                }
                result[current_len + prefix_len] = 0;
                current_len += prefix_len;
            } else {
                size_t prefix_len = wstring_len(config->file_prefix_w);
                for (size_t j = 0; j < prefix_len; j++) {
                    result[current_len + j] = config->file_prefix_w[j];
                }
                result[current_len + prefix_len] = 0;
                current_len += prefix_len;
            }
            // Append name
            size_t name_len = wstring_len(ent->name);
            for (size_t j = 0; j < name_len; j++) {
                result[current_len + j] = ent->name[j];
            }
            result[current_len + name_len] = 0;
        }
    }
    
    wfileent_list_free(list);
    return result;
}

int sfx_delete(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFDelete(full_path);
}

int sfx_rename(const drive_config *config, const char* szOldName, const char* szNewName) {
    char old_path[MAX_PATH];
    char new_path[MAX_PATH];
    sfx_toRealPath(config, old_path, sizeof(old_path), szOldName);
    sfx_toRealPath(config, new_path, sizeof(new_path), szNewName);
    return SFRename(old_path, new_path);
}

uint32_t sfx_getAttrEx(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFGetAttrEx(full_path);
}

int64_t sfx_getSize(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);

    int fd = SFOpenReadOnly(full_path);
    if (!is_valid_fd(fd))
        return 0;
    int64_t size = 0;
    size = SFGetSize(fd);
    SFClose(fd);
    return size;
}

// Helper function to check if file descriptor is valid
// Return value: < -1000 or positive means success, 0 or -1 means failure
int is_valid_fd(int fd) {
    return (fd > 0 || fd < -1000);
}

int sfx_create(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFCreate(full_path);
}

int sfx_open(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFOpen(full_path);
}

int sfx_openReadOnly(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFOpenReadOnly(full_path);
}

int sfx_openW(const drive_config *config, const uint16_t* localPath) {
    uint16_t buf[MAX_PATH];
    uint16_t *full_path = sfx_toRealPathW(config, buf, sizeof(buf), localPath);
    return SFOpenW(full_path);
}

int sfx_close(const drive_config *config, int fd) {
    return SFClose(fd);
}

// Getter/setter functions for system variables
int sfx_get_io_slowdown(void) {
    return io_slowdown;
}

void sfx_set_io_slowdown(int ms) {
    io_slowdown = ms;
}

uint32_t sfx_read(const drive_config *config, int fd, uint8_t *buffer, uint32_t length) {
    uint32_t result = SFRead(fd, buffer, length);
    if (io_slowdown > 0 && result > 0) {
        usleep(io_slowdown * 1000);  // Convert milliseconds to microseconds
    }
    return result;
}

uint32_t sfx_write(const drive_config *config, int fd, uint8_t *buffer, uint32_t length) {
    uint32_t result = SFWrite(fd, buffer, length);
    if (io_slowdown > 0 && result > 0) {
        usleep(io_slowdown * 1000);  // Convert milliseconds to microseconds
    }
    return result;
}

size_t sfx_seek(const drive_config *config, int fd, ssize_t offset, int whence) {
    return SFSeek(fd, offset, whence);
}

uint32_t sfx_seek32(const drive_config *config, int fd, int32_t offset, int whence) {
    return SFSeek32(fd, offset, whence);
}

int64_t sfx_seek64(const drive_config *config, int fd, int64_t offset, int whence) {
    return SFSeek64(fd, offset, whence);
}

uint32_t sfx_getAttr(const drive_config *config, int fd) {
    return SFGetAttr(fd);
}

// Note: SFReadv may not be implemented in the library
// Uncomment when available:
// int sfx_readv(config, int fd, const struct iovec *iov, int iovcnt) {
//     return SFReadv(fd, iov, iovcnt);
// }

int sfx_setSize(const drive_config *config, int fd, int64_t size) {
    return SFSetSize(fd, size);
}

int sfx_getTime(const drive_config *config, int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time) {
    return SFGetTime(fd, create_time, modify_time, access_time);
}

int sfx_setTime(const drive_config *config, int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time) {
    return SFSetTime(fd, create_time, modify_time, access_time);
}

int sfx_findDirFile(const drive_config *config, const char* path, const char* file, char* filename) {
    char path_buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, path_buf, sizeof(path_buf), path);
    return SFFindDirFile(full_path, file, filename);
}

int sfx_openAsDir(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFOpenAsDir(full_path);
}

int sfx_getCapacity(const drive_config *config, const char* localPath, int64_t* total_size, int64_t* free_size) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFGetCapacity(full_path, total_size, free_size);
}

char *sfx_readHeader(const drive_config *config, const char* localPath, int bytes) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    
    int fd = SFOpenReadOnly(full_path);
    if (!is_valid_fd(fd)) {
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
    
    int bytes_read = sfx_read(config, fd, (uint8_t*)buffer, bytes);
    SFClose(fd);
    
    if (bytes_read < 0) {
        free(buffer);
        logwarn_fmt("Failed to read file header: %s", full_path);
        return NULL;
    }
    
    buffer[bytes_read] = '\0'; // Null terminate
    return buffer;
}

int sfx_newDir(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFNewDir(full_path);
}

int sfx_removeDir(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    return SFRemoveDir(full_path);
}

int sfx_format(const drive_config *config, const char* localPath) {
    char buf[MAX_PATH];
    char* full_path = sfx_toRealPath(config, buf, sizeof(buf), localPath);
    fprintf(stderr, "SFFormat [%s]\n", full_path);
    int ret = SFFormat(full_path);
    fprintf(stderr, "Result = %d\n", ret);
    return ret;
}

// Temporary file/directory management
typedef struct TempItem {
    char* path;
    int is_dir;  // 1 for directory, 0 for file
    const drive_config *config;  // Store config for cleanup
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
static bool ensure_tmp_dir(const drive_config *config) {
    // Check if /tmp exists
    uint32_t attr = sfx_getAttrEx(config, "/tmp");
    if (attr == FILE_ATTR_INVALID) {
        // /tmp doesn't exist, create it
        int result = sfx_newDir(config, "/tmp");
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
static void add_temp_item(const drive_config *config, const char* path, int is_dir) {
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
    item->config = config;  // Store config pointer
    item->next = temp_list;
    temp_list = item;
}

// Cleanup all temporary files and directories
void sfx_cleanupTempFiles(void) {
    TempItem* current = temp_list;
    while (current) {
        TempItem* next = current->next;
        
        // Only cleanup if config is still valid (not destroyed)
        if (current->config) {
            if (current->is_dir) {
                // Remove directory using sfx_removeDir
                int result = sfx_removeDir(current->config, current->path);
                if (result != 0) {
                    logwarn_fmt("Failed to remove temp directory: %s (%s)", current->path, getErrorName(result));
                } else {
                    loginfo_fmt("Removed temp directory: %s", current->path);
                }
            } else {
                // Remove file using sfx_delete
                int result = sfx_delete(current->config, current->path);
                if (result != 0) {
                    logwarn_fmt("Failed to remove temp file: %s (%s)", current->path, getErrorName(result));
                } else {
                    loginfo_fmt("Removed temp file: %s", current->path);
                }
            }
        }
        
        if (current->path) {
            free(current->path);
            current->path = NULL;
        }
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
char* sfx_createTempFile(const drive_config *config, const char* prefix, const char* suffix) {
    if (!prefix) {
        prefix = "/tmp/tmp-";
    }
    if (!suffix) {
        suffix = "";
    }
    
    if (!ensure_tmp_dir(config))
        return NULL;
    
    register_cleanup();
    
    // Generate random name and try to create file
    char path[MAX_PATH];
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
        uint32_t attr = sfx_getAttrEx(config, path);
        if (attr == FILE_ATTR_INVALID) {
            // File doesn't exist, try to create it
            int fd = sfx_create(config, path);
            if (is_valid_fd(fd)) {
                // Successfully created (fd > 0 or fd < -1000)
                sfx_close(config, fd);
                char* result_path = strdup(path);
                if (result_path) {
                    add_temp_item(config, result_path, 0);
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
char* sfx_createTempDir(const drive_config *config, const char* prefix, const char* suffix) {
    if (!prefix) {
        prefix = "/tmp/tmp-";
    }
    if (!suffix) {
        suffix = "";
    }
    
    if (!ensure_tmp_dir(config))
        return NULL;
    
    register_cleanup();
    
    // Generate random name and try to create directory
    char path[MAX_PATH];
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
        uint32_t attr = sfx_getAttrEx(config, path);
        if (attr == FILE_ATTR_INVALID) {
            // Directory doesn't exist, try to create it
            int result = sfx_newDir(config, path);
            // Note: SFNewDir may use different convention than SFCreate (returns 0 on success)
            if (result == 0) {
                // Successfully created
                char* result_path = strdup(path);
                if (result_path) {
                    add_temp_item(config, result_path, 1);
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

// Label operations
char* sfx_get_label(const drive_config *config) {
    const char* label_path = "/.rc/LABEL";

    uint32_t attr = sfx_getAttrEx(config, label_path);
    if (attr == FILE_ATTR_DIR) {
        fprintf(stderr, "%s is a directory\n", label_path);
        return NULL;
    }
    if (attr == FILE_ATTR_INVALID) {
        fprintf(stderr, "%s does not exist\n", label_path);
        return NULL;
    }

    char* content = sfx_readHeader(config, label_path, 1024);
    if (!content) {
        return NULL;
    }

    // Trim trailing whitespace/newlines
    size_t len = strlen(content);
    while (len > 0 && (content[len-1] == '\n' || content[len-1] == '\r' || content[len-1] == ' ')) {
        content[--len] = '\0';
    }

    return content;
}

int sfx_set_label(const drive_config *config, const char* label) {
    // First ensure the /.rc directory exists
    uint32_t attr = sfx_getAttrEx(config, "/.rc");
    if (attr != FILE_ATTR_DIR) {
        if (attr != FILE_ATTR_INVALID) {
            fprintf(stderr, "/.rc exists but is not a directory\n");
            return -1;
        }
        int result = sfx_newDir(config, "/.rc");
        if (result != 0) {
            logerror_fmt("Failed to create /.rc directory: %s", getErrorName(result));
            return result;
        }
    }

    const char* label_path = "/.rc/LABEL";

    // Create or overwrite the label file
    int fd = sfx_create(config, label_path);
    if (fd < 0) {
        logerror_fmt("Failed to create label file %s: %s", label_path, getErrorName(fd));
        return fd;
    }

    // Write the label content
    size_t label_len = strlen(label);
    uint32_t written = sfx_write(config, fd, (uint8_t*)label, label_len);
    if (written != label_len) {
        logerror_fmt("Failed to write complete label to %s", label_path);
        sfx_close(config, fd);
        return -1;
    }

    sfx_close(config, fd);
    return 0;
}
