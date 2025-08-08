#ifndef __SF_BASE_H
#define __SF_BASE_H

#include <stdbool.h>
#include "sf-api.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // Constants for file list parsing
    char DIR_HEAD[20];
    char FILE_HEAD[20];
    char HEAD_SEPARATOR[20];
    char ITEM_SEPARATOR[20];
    int DIR_HEAD_LEN;
    int FILE_HEAD_LEN;
    int HEAD_SEPARATOR_LEN;
    int ITEM_SEPARATOR_LEN;
    
    char DIR_PREFIX[20];
    char FILE_PREFIX[20];
    int DIR_PREFIX_LEN;
    int FILE_PREFIX_LEN;

    // Global variables for options
    char password[256];
    int use_password;

    char drive_name[256];
    int use_specific_drive;

    int partition_number;
    int use_specific_partition;

    bool loadDefaultPassword();
    bool loadDefaultDrive();
    bool loadDefaultPartition();
    bool loadDefaults();
    
    bool connect();
    bool disconnect();
    void setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);

    // Path manipulation functions
    char* buildPartitionPath(const char* path);
    char* buildPartitionPathWithDrive(const char* drive, int partition, const char* path);

    // Drive and partition management
    int getAvailablePartitions(const char* drive, int* partitions, int max_partitions);
    bool isValidPartition(const char* drive, int partition);
    uint64_t getPartitionSize(const char* drive, int partition);

    // File operations with partition prefix
    int SFGetFileListWithPartition(const char* path, char* szList, unsigned int i_len);
    int SFDeleteWithPartition(const char* szFileName);
    int SFRenameWithPartition(const char* szOldName, const char* szNewName);
    uint32_t SFGetAttrExWithPartition(const char* szFileName);

    // Utility functions
    void setDrive(const char* drive);
    void setPartition(int partition);
    void setPassword(const char* pwd);
    const char* getCurrentDrive();
    int getCurrentPartition();
    const char* getCurrentPassword();

    // Error handling
    void printError(const char* operation, int error_code);
    bool checkError(int error_code, const char* operation);

#ifdef __cplusplus
}
#endif

#endif
