#ifndef SF_API_H
#define SF_API_H

#include <stdint.h>
#include <sys/types.h>

#include "fsshellc_lib.h"

// Driver mode constants
#define DRIVER_USB_SCSI 1

#define ERROR_CODE_NONE 0
#define ERROR_CODE_OUT_MEM 1
#define ERROR_CODE_INVALID_HANDLE 2
#define ERROR_CODE_PARAM_ILL 3
#define ERROR_CODE_DATA_IO_ERROR 4
#define ERROR_CODE_DATA_NOT_INIT 5
#define ERROR_CODE_DATA_NOT_FINAL 6

#define ERROR_CODE_DISK_SECTOR_LEN_ILL 100
#define ERROR_CODE_DISK_NO_CACHE 101
#define ERROR_CODE_DISK_NOT_INIT 102
#define ERROR_CODE_DISK_CHS_OUT_PF_RANGE 103
#define ERROR_CODE_DISK_CHS_BAD 104
#define ERROR_CODE_DISK_CHS_ERROR 105

#define ERROR_CODE_CLUSTER_NOT_INIT 200
#define ERROR_CODE_CLUSTER_NO_FREE_ID 201
#define ERROR_CODE_CLUSTER_NOT_ENOUGH 202
#define ERROR_CODE_CLUSTER_OPRA_ILL 203
#define ERROR_CODE_CLUSTER_CHAIN_LESS 204

#define ERROR_CODE_PARTITION_TABLE_ILL 300
#define ERROR_CODE_PARTITION_NOT_EXISTS 301
#define ERROR_CODE_PARTITION_MOUNT 302
#define ERROR_CODE_PARTITION_UNMOUNT 303
#define ERROR_CODE_ITEM_UNKNOWN_CLASS 400
#define ERROR_CODE_ITEM_PATH_NOT_EXISTS 401
#define ERROR_CODE_ITEM_ERROR 402
#define ERROR_CODE_ITEM_EXISTS 403
#define ERROR_CODE_ITEM_NOT_EXISTS 404
#define ERROR_CODE_ITEM_INVALID 405
#define ERROR_CODE_ITEM_OBJECT_EMPTY 406
#define ERROR_CODE_ITEM_OBJECT_NOT_EMPTY 407
#define ERROR_CODE_ITEM_IN_USE 408

#define ERROR_CODE_STORAGE_NOT_EXISTS 500
#define ERROR_CODE_EXTERNAL_BASE 1000
#define ERROR_CODE_NOT_HANDLED 0xFFFFFFFE
#define ERROR_CODE_NOT_SUPPORT 0xFFFFFFFF

// 3.2FSUDisk 设备错误列表
#define ERROR_CODE_FSUDISK_RESULT_OK 0
#define ERROR_CODE_FSUDISK_BASE 1000
#define ERROR_CODE_FSUDISK_NOT_HANDLED 0xFFFFFFFE

// 内核库(FSKernel)错误列表
#define ERROR_CODE_FSKERNEL_RESULT_OK 0
#define ERROR_CODE_FSKERNEL_MEM_OUT 1000
#define ERROR_CODE_FSKERNEL_NOT_INIT 1001
#define ERROR_CODE_FSKERNEL_FSSYSTEM_NULL 1002
#define ERROR_CODE_FSKERNEL_STORAGE_MANAGER_NULL 1003
#define ERROR_CODE_FSKERNEL_STORAGE_INDEX_ERROR 1004
#define ERROR_CODE_FSKERNEL_STORAGE_MOUNTED 1005
#define ERROR_CODE_FSKERNEL_STORAGE_FREE_SECTOR_NOT_ENOUGH 1006
#define ERROR_CODE_FSKERNEL_EXLIB_GET_SECTOR_COUNT_FAIL 1007
#define ERROR_CODE_FSKERNEL_PARTITION_INDEX_ERROR 1008
#define ERROR_CODE_FSKERNEL_PARTITION_MOUNT_FAIL 1009

// 物理设备错误列表
#define ERROR_CODE_DEVICE_RESULT_OK 0
#define ERROR_CODE_DEVICE_LIB_LOST 1050
#define ERROR_CODE_DEVICE_LIB_ERROR 1051
#define ERROR_CODE_DEVICE_NO_DRIVES 1052
#define ERROR_CODE_DEVICE_IO_ERROR 1053
#define ERROR_CODE_DEVICE_ACCESS_DENIED 1054
#define ERROR_CODE_DEVICE_OPEN_FAIL 1055
#define ERROR_CODE_DEVICE_NOT_USB20 1056
#define ERROR_CODE_DEVICE_NOT_USB20_DEV 1057
#define ERROR_CODE_DEVICE_NOT_USB20_HUB 1058
#define ERROR_CODE_DEVICE_INQUIRY_FAIL 1059
#define ERROR_CODE_DEVICE_INVALID_VENDOR 1060

// 外壳库(FSShell)错误列表
#define ERROR_CODE_FSSHELL_RESULT_OK 0
#define ERROR_CODE_FSSHELL_MEM_OUT 1100
#define ERROR_CODE_FSSHELL_INVALID_HANDLE 1101
#define ERROR_CODE_FSSHELL_INVALID_DRIVE 1102
#define ERROR_CODE_FSSHELL_HANDLED_DRIVE 1103
#define ERROR_CODE_FSSHELL_NOT_INIT_DRIVE 1104
#define ERROR_CODE_FSSHELL_PASSWORD_ERROR 1105
#define ERROR_CODE_FSSHELL_DATA_ROOT_ERROR 1106
#define ERROR_CODE_FSSHELL_DATA_RES_ERROR 1107
#define ERROR_CODE_FSSHELL_DATA_RES_NO_KERNEL 1108
#define ERROR_CODE_FSSHELL_DATA_SYSTEM_ERROR 1109
#define ERROR_CODE_FSSHELL_INIT_KERNEL_ERROR 1110
#define ERROR_CODE_FSSHELL_DISK_ERROR 1111
#define ERROR_CODE_FSSHELL_DISK_NOT_FOUND 1112
#define ERROR_CODE_FSSHELL_DISK_INDEX_ERROR 1113
#define ERROR_CODE_FSSHELL_DISK_NO_PARTITION 1114
#define ERROR_CODE_FSSHELL_GET_SERAILNUMBER_ERROR 1115
#define ERROR_CODE_FSSHELL_NOT_LOGGED 1116
#define ERROR_CODE_FSSHELL_SET_PASSWORD_ERROR 1117
#define ERROR_CODE_FSSHELL_LOGOUT_ERROR 1118
#define ERROR_CODE_FSSHELL_HIDDEN_AREA_FINAL_ERROR 1119
#define ERROR_CODE_FSSHELL_NO_DRIVES 1120
#define ERROR_CODE_FSSHELL_NO_FSUDISK_DRIVES 1121
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_RUNNING 1124
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_FORMAT_ERROR 1125
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_OVER_SIZE 1126
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_ACCESS_DENY 1127
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ERROR 1128

// Function pointer types matching the exported functions
typedef int (*SFDiskSetDriverModeFunc)(int nDriverMode);
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();
typedef int (*SFDiskSetPasswordFunc)(const char * szNewPwd);
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef unsigned int (*SFGetAttrExFunc)(const char * localPath);
typedef int (*SFFormatFunc)(const char * szRootDir);
typedef int (*SFDiskUpdateCDROMFunc)(const char * szDrive, const char * szISOFile, void * pCallBack, size_t pCustomData);
typedef int (*SFDeleteFunc)(const char * localPath);
typedef int (*SFRenameFunc)(const char * szOldName, const char * szNewName);
typedef int (*SFDiskGetDrivesFunc)(char * szDrives, int nBufferLength);

// External function declarations for the actual exported functions
#ifdef __cplusplus
extern "C" {
#endif

extern int SFDiskSetDriverMode(int nDriverMode);
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskOpenAsUser(const char * szDrive, const char * szUser, const char * szPwd);
extern int SFDiskClose();
extern int SFDiskSetPassword(const char * szNewPwd);
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);

/**
 * return char count
 */
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);

extern unsigned int SFGetAttrEx(const char * localPath);
extern int SFFormat(const char * szRootDir);
extern int SFDiskUpdateCDROM(const char * szDrive, const char * szISOFile, void * pCallBack, size_t pCustomData);
extern int SFDiskUpdateCDROMWithFileHandle(const char * szDrive, size_t hISOFile, void * pCallBack, size_t pCustomData);
extern int SFDelete(const char * localPath);
extern int SFRename(const char * szOldName, const char * szNewName);

/**
 * return char count
 */
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

// Utility functions
extern const char* getErrorName(int code);

#ifdef __cplusplus
}
#endif

#endif // SF_API_H
