#ifndef __SF_BASE_H
#define __SF_BASE_H

#include <stdbool.h>
#include <stdint.h>
#include "sf-api.h"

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
    bool SFStart();
    bool SFStop();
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
    char *sfx_getFileList(const char* path, int *count, int *errorCode);
    int sfx_delete(const char* localPath);
    int sfx_rename(const char* szOldName, const char* szNewName);
    uint32_t sfx_getAttrEx(const char* localPath);
    int64_t sfx_getSize(const char* localPath);
    int sfx_create(const char* filename);
    int sfx_open(const char* filename);
    int sfx_openReadOnly(const char* filename);
    char *SFReadFileHeader(const char* localPath, int bytes);
    int sfx_openW(const uint16_t* localPath);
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

#ifdef __cplusplus
}
#endif

#endif
