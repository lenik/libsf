#ifndef __SF_BASE_H
#define __SF_BASE_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/uio.h>  // for struct iovec
#include "sf-api.h"
#include "string_list.h"
#include "wstring_list.h"
#include "fileent_list.h"
#include "wfileent_list.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // Constants for file list parsing
    extern char DIR_HEAD[20];
    extern char FILE_HEAD[20];
    extern char HEAD_SEPARATOR[20];
    extern char ITEM_SEPARATOR[20];
    extern int DIR_HEAD_LEN;
    extern int FILE_HEAD_LEN;
    extern int HEAD_SEPARATOR_LEN;
    extern int ITEM_SEPARATOR_LEN;
    
    extern char DIR_PREFIX[20];
    extern char FILE_PREFIX[20];
    extern int DIR_PREFIX_LEN;
    extern int FILE_PREFIX_LEN;

    // Global variables for options
    extern char password[256];
    extern int use_password;

    extern char drive_name[256];
    extern int use_specific_drive;

    extern int partition_number;
    extern int use_specific_partition;

    // System variables
    extern int io_slowdown;  // Milliseconds to sleep between each block read/write

    // Basic configuration functions
    void sfx_setDrive(const char* drive);
    void sfx_setPartition(int partition);
    void sfx_setPassword(const char* pwd);
    const char* sfx_getCurrentDrive();
    int sfx_getCurrentPartition();
    const char* sfx_getCurrentPassword();

    // Default loading functions
    bool sfx_loadDefaultPassword();
    bool sfx_loadDefaultDrive();
    bool sfx_loadDefaultPartition();
    bool sfx_loadDefaults();
    
    // Connection management
    bool sfx_start();
    bool sfx_stop();
    void setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);

    // Path manipulation functions
    char* toRealPath(char *buf, int buf_size, const char* path);
    char* toQPath(char *buf, int buf_size, const char* drive, int partition, const char* path);

    // Drive and partition management
    int sfx_getAvailablePartitions(const char* drive, int* partitions, int max_partitions);
    bool sfx_isValidPartition(const char* drive, int partition);
    uint64_t sfx_getPartitionSize(const char* drive, int type, int partition);
    int sfx_getPartitionCount(const char* drive);

    // File operations with partition prefix
    fileent_list *sfx_readDir(const char* path, int *errorCode);
    wfileent_list *sfx_readDirW(const uint16_t* path, int *errorCode);
    // Legacy wrapper for Vala compatibility (returns old "::" separated format)
    char* sfx_readDir_legacy(const char* path, int *count, int *errorCode);
    uint16_t* sfx_readDirW_legacy(const uint16_t* path, int *count, int *errorCode);
    int32_t sfx_getFileList(const char *path, char *szFileList, uint32_t i_len);
    int sfx_delete(const char* localPath);
    int sfx_rename(const char* szOldName, const char* szNewName);
    uint32_t sfx_getAttrEx(const char* localPath);
    int64_t sfx_getSize(const char* localPath);
    
    // create/open functions return fd, need to be closed by sfx_close.
    int sfx_create(const char* filename);
    int sfx_open(const char* filename);
    int sfx_openReadOnly(const char* filename);
    int sfx_openW(const uint16_t* localPath);
    int sfx_close(int fd);

    int sfx_newDir(const char* localPath);
    int sfx_removeDir(const char* localPath);
    int sfx_format(const char* rootDir);

    // Temporary file/directory management
    char* sfx_createTempFile(const char* prefix, const char* suffix);
    char* sfx_createTempDir(const char* prefix, const char* suffix);
    void sfx_cleanupTempFiles(void);

    // Error handling
    void printError(const char* operation, int error_code);
    bool checkError(int error_code, const char* operation);

    // I/O wrapper functions with slowdown support
    int sfx_get_io_slowdown(void);
    void sfx_set_io_slowdown(int ms);
    uint32_t sfx_read(int fd, uint8_t *buffer, uint32_t length);
    uint32_t sfx_write(int fd, uint8_t *buffer, uint32_t length);
    size_t sfx_seek(int fd, ssize_t offset, int whence);
    uint32_t sfx_seek32(int fd, int32_t offset, int whence);
    int64_t sfx_seek64(int fd, int64_t offset, int whence);
    uint32_t sfx_getAttr(int fd);
    // Note: sfx_readv not available - SFReadv not implemented in library
    // int sfx_readv(int fd, const struct iovec *iov, int iovcnt);
    int sfx_setSize(int fd, int64_t size);
    int sfx_getTime(int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time);
    int sfx_setTime(int fd, int64_t *create_time, int64_t *modify_time, int64_t *access_time);
    char *sfx_readHeader(const char* localPath, int bytes);
    
    // Additional file operations
    int sfx_findDirFile(const char* path, const char* file, char* filename);
    int32_t sfx_getFileListW(const uint16_t* path, uint16_t* szFileList, uint32_t i_len);
    int sfx_openAsDir(const char* localPath);
    int sfx_getCapacity(const char* localPath, int64_t* total_size, int64_t* free_size);

    // Helper function to check if file descriptor is valid
    // Return value: < -1000 or positive means success, 0 or -1 means failure
    int sfx_is_valid_fd(int fd);

#ifdef __cplusplus
}
#endif

#endif
