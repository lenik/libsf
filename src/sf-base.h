#ifndef __SF_BASE_H
#define __SF_BASE_H

#include <bas/io/fileent_list.h>
#include <bas/io/wfileent_list.h>

#include <sys/uio.h>  // for struct iovec

#include <stdbool.h>
#include <stdint.h>

#define DIR_HEAD_MAX        20
#define FILE_HEAD_MAX       20
#define HEAD_SEPARATOR_MAX  20
#define ITEM_SEPARATOR_MAX  20
#define DIR_PREFIX_MAX      (DIR_HEAD_MAX + HEAD_SEPARATOR_MAX)
#define FILE_PREFIX_MAX     (FILE_HEAD_MAX + HEAD_SEPARATOR_MAX)
#define USER_NAME_MAX       250
#define PASSWORD_MAX        250
#define DRIVE_MAX           250
#define MAX_PATH            512

typedef struct __drive_config {
    char dir_head[DIR_HEAD_MAX + 1];
    char file_head[FILE_HEAD_MAX + 1];
    char head_separator[HEAD_SEPARATOR_MAX + 1];
    char item_separator[ITEM_SEPARATOR_MAX + 1];
    int dir_head_len;
    int file_head_len;
    int head_separator_len;
    int item_separator_len;
    char dir_prefix[DIR_PREFIX_MAX + 1];
    char file_prefix[FILE_PREFIX_MAX + 1];
    int dir_prefix_len;
    int file_prefix_len;
    
    uint16_t dir_head_w[DIR_HEAD_MAX + 1];
    uint16_t file_head_w[FILE_HEAD_MAX + 1];
    uint16_t head_separator_w[HEAD_SEPARATOR_MAX + 1];
    uint16_t item_separator_w[ITEM_SEPARATOR_MAX + 1];
    uint16_t dir_prefix_w[DIR_PREFIX_MAX + 1];
    uint16_t file_prefix_w[FILE_PREFIX_MAX + 1];

    char user_name[USER_NAME_MAX];
    char password[PASSWORD_MAX];
    char drive[DRIVE_MAX];
    int partition;
    char workdir[MAX_PATH];  // Current working directory for this drive

    bool user_name_specified;
    bool password_specified;
    bool drive_specified;
    bool partition_specified;
    bool workdir_specified;
} drive_config;

#ifdef __cplusplus
extern "C"
{
#endif

// System variables
extern int io_slowdown;  // Milliseconds to sleep between each block read/write

// Error handling
void printError(const char* operation, int error_code);
bool checkError(int error_code, const char* operation);

void drive_config_init_separators(drive_config *config, const char *dirHead, const char *fileHead, const char *headSeparator, const char *itemSeparator);
void drive_config_init(drive_config *config, const char *userName, const char *password, const char *drive, int partition);
drive_config * drive_config_new(const char *userName, const char *password, const char *drive, int partition);
void drive_config_destroy(drive_config *config);
drive_config *drive_config_dup(const drive_config *src, const char *drive, int partition);

const char* drive_config_get_drive(const drive_config *config);
int drive_config_get_partition(const drive_config *config);
const char* drive_config_get_user_name(const drive_config *config);
const char* drive_config_get_password(const drive_config *config);
const char* drive_config_get_workdir(const drive_config *config);

void drive_config_drive(drive_config *config, const char* drive);
void drive_config_partition(drive_config *config, int partition);
void drive_config_user_name(drive_config *config, const char* user_name);
void drive_config_password(drive_config *config, const char* pwd);
void drive_config_workdir(drive_config *config, const char* workdir);

bool drive_config_is_active(const drive_config *config);
bool drive_config_is_user_name_specified(const drive_config *config);
bool drive_config_is_password_specified(const drive_config *config);
bool drive_config_is_workdir_specified(const drive_config *config);
bool drive_config_is_drive_specified(const drive_config *config);
bool drive_config_is_partition_specified(const drive_config *config);

const drive_config *sfx_get_config();
bool sfx_use(const drive_config *config);

// Default loading functions
bool drive_config_loadDefaultPassword(drive_config *config);
bool drive_config_loadDefaultDrive(drive_config *config);
bool drive_config_loadDefaultPartition(drive_config *config);
bool drive_config_loadDefaults(drive_config *config);

// Connection management
drive_config *sfx_init();
bool sfx_start(const drive_config *config);
bool sfx_stop(const drive_config *config);
void sfx_setFileListSeparators(drive_config *config, const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);

// Path manipulation functions
char* sfx_toRealPath(const drive_config *config, char *buf, int buf_size, const char* path);
char* toQPath(char *buf, int buf_size, const char* drive, int partition, const char* path);

uint16_t* sfx_toRealPathW(const drive_config *config, uint16_t *buf, int buf_len, const uint16_t* path);
// uint16_t* toQPathW(uint16_t *buf, int buf_len, const char* drive, const char* path);

// Drive and partition management
int sfx_getAvailablePartitions(const char* drive, int* partitions, int max_partitions);
bool sfx_isValidPartition(const char* drive, int partition);
uint64_t sfx_getPartitionSize(const char* drive, int type, int partition);
int sfx_getPartitionCount(const char* drive);

// File operations with partition prefix
fileent_list *sfx_readDir(const drive_config *config, const char* path, int *errorCode);
wfileent_list *sfx_readDirW(const drive_config *config, const uint16_t* path, int *errorCode);
// Legacy wrapper for Vala compatibility (returns old "::" separated format)
char* sfx_readDir_legacy(const drive_config *config, const char* path, int *count, int *errorCode);
uint16_t* sfx_readDirW_legacy(const drive_config *config, const uint16_t* path, int *count, int *errorCode);
int32_t sfx_getFileList(const drive_config *config, const char *path, char *szFileList, uint32_t i_len);
int sfx_delete(const drive_config *config, const char* localPath);
int sfx_rename(const drive_config *config, const char* szOldName, const char* szNewName);
uint32_t sfx_getAttrEx(const drive_config *config, const char* localPath);
int64_t sfx_getSize(const drive_config *config, const char* localPath);

// create/open functions return fd, need to be closed by sfx_close.
int sfx_create(const drive_config *config, const char* filename);
int sfx_open(const drive_config *config, const char* filename);
int sfx_openReadOnly(const drive_config *config, const char* filename);
int sfx_openW(const drive_config *config, const uint16_t* localPath);
int sfx_close(const drive_config *config, int fd);

int sfx_newDir(const drive_config *config, const char* localPath);
int sfx_removeDir(const drive_config *config, const char* localPath);
int sfx_format(const drive_config *config, const char* rootDir);

// Temporary file/directory management
char* sfx_createTempFile(const drive_config *config, const char* prefix, const char* suffix);
char* sfx_createTempDir(const drive_config *config, const char* prefix, const char* suffix);
void sfx_cleanupTempFiles(void);

// I/O wrapper functions with slowdown support
int sfx_get_io_slowdown(void);
void sfx_set_io_slowdown(int ms);
uint32_t sfx_read(const drive_config *config, int fd, uint8_t *buffer, uint32_t length);
uint32_t sfx_write(const drive_config *config, int fd, uint8_t *buffer, uint32_t length);
size_t sfx_seek(const drive_config *config, int fd, ssize_t offset, int whence);
uint32_t sfx_seek32(const drive_config *config, int fd, int32_t offset, int whence);
int64_t sfx_seek64(const drive_config *config, int fd, int64_t offset, int whence);
uint32_t sfx_getAttr(const drive_config *config, int fd);
// Note: sfx_readv not available - SFReadv not implemented in library
// int sfx_readv(int fd, const struct iovec *iov, int iovcnt);
int sfx_setSize(const drive_config *config, int fd, int64_t size);
int sfx_getTime(const drive_config *config, int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time);
int sfx_setTime(const drive_config *config, int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time);
char *sfx_readHeader(const drive_config *config, const char* localPath, int bytes);

// Additional file operations
int sfx_findDirFile(const drive_config *config, const char* path, const char* file, char* filename);
int32_t sfx_getFileListW(const drive_config *config, const uint16_t* path, uint16_t* szFileList, uint32_t i_len);
int sfx_openAsDir(const drive_config *config, const char* localPath);
int sfx_getCapacity(const drive_config *config, const char* localPath, int64_t* total_size, int64_t* free_size);

// Label operations
char* sfx_get_label(const drive_config *config);
int sfx_set_label(const drive_config *config, const char* label);

// Helper function to check if file descriptor is valid
// Return value: < -1000 or positive means success, 0 or -1 means failure
int is_valid_fd(int fd);

#ifdef __cplusplus
}
#endif

#endif
