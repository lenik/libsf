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
    void setDrive(const char* drive);
    void setPartition(int partition);
    void setPassword(const char* pwd);
    const char* getCurrentDrive();
    int getCurrentPartition();
    const char* getCurrentPassword();

    // Default loading functions
    bool loadDefaultPassword();
    bool loadDefaultDrive();
    bool loadDefaultPartition();
    bool loadDefaults();
    
    // Connection management
    bool SFStart();
    bool SFStop();
    void setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);

    // Path manipulation functions
    char* toRealPath(char *buf, int buf_size, const char* path);
    char* toQPath(char *buf, int buf_size, const char* drive, int partition, const char* path);

    // Drive and partition management
    int getAvailablePartitions(const char* drive, int* partitions, int max_partitions);
    bool isValidPartition(const char* drive, int partition);
    uint64_t getPartitionSize(const char* drive, int type, int partition);
    int getPartitionCount(const char* drive);

    // File operations with partition prefix
    char *SFGetFileListLocal(const char* path, int *count, int *errorCode);
    int SFDeleteLocal(const char* localPath);
    int SFRenameLocal(const char* szOldName, const char* szNewName);
    uint32_t SFGetAttrExLocal(const char* localPath);
    int64_t SFGetSizeLocal(const char* localPath);
    char *SFReadFileHeader(const char* localPath, int bytes);
    int SFNewDirLocal(const char* path);
    int SFRemoveDirLocal(const char* path);
    int SFCreateLocal(const char* filename);
    int SFOpenLocal(const char* filename);
    int SFOpenReadOnlyLocal(const char* filename);
    int SFFormatLocal(const char* rootDir);
    
    int SFNewDirLocal(const char* localPath);
    int SFRemoveDirLocal(const char* localPath);

    int SFCreateLocal(const char* localPath);
    int SFOpenLocal(const char* localPath);
    int SFOpenReadOnlyLocal(const char* localPath);
    int SFOpenWLocal(const uint16_t* localPath);
    
    // Error handling
    void printError(const char* operation, int error_code);
    bool checkError(int error_code, const char* operation);

#ifdef __cplusplus
}
#endif

#endif
