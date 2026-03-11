#ifndef SF_API_H
#define SF_API_H

#include <sys/types.h>
#include <sys/uio.h>

#include <stdint.h>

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

// Basic structs previously supplied via fsshellc_lib.h (duplicated here to
// avoid exposing that header directly to the rest of the codebase).
#ifndef FS_SHELLC_LIB_H
#define MAX_PATH 512

#define FILE_POINTER_INVALID ((uint32_t)-1)
//#define FILE_ATTR_INVALID 0xFFFFFFFF
#define FILE_ATTR_INVALID ((uint32_t)-1)
#define FILE_ATTR_DIR	0x00000010

#define PARTITION_TYPE_INVALID  0
#define PARTITION_TYPE_CDROM    1
#define PARTITION_TYPE_PUBLIC   2
#define PARTITION_TYPE_SECURE   3
#define PARTITION_TYPE_HIDDEN   4

    struct TFSLUNInfo {
        uint32_t m_DevLUN;
        uint32_t m_SysLUN;
        uint32_t m_Type;
        uint8_t  m_Path[4];
        uint32_t m_PermReadOnly;
        uint32_t m_TempReadOnly;
        uint64_t m_Size;
        uint64_t m_BuiltInSize;
    };

    struct TFSLUNInfoList {
        struct TFSLUNInfo m_List[8];
    };

    struct TFSLUNReadOnlyInfo {
        uint32_t m_DevLUN;
        int32_t  m_ReadOnly;
    };

    struct TFSLUNReadOnlyInfoList {
        struct TFSLUNReadOnlyInfo m_List[8];
    };
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Wrapper API – all fsshellc calls go through these functions so that
// parameters and results are logged verbosely. To call the underlying
// library directly, include this header with SF_NO_WRAP defined.
int sf_diskSetDriverMode(int nDriverMode);
int sf_diskGetCount(void);
int sf_diskGetCountByID(uint16_t wVID, uint16_t wPID);
int sf_diskSetUSBTransHelper(size_t helper_control_transfer, size_t helper_bulk_transfer);
int sf_diskGetDrives(char *szDrives, int nBufferLength);
int sf_diskGetConnectionAddress(const char *szDrive, uint32_t *nBusNum, uint32_t *nDevAddr);
int sf_diskGetSN(const char *szDrive, char *szSerial, int32_t nBufferLength);
int sf_diskGetCapacity(const char *szDrive, int64_t *nSize);
int sf_diskGetLUNInfoList(const char *szDrive, struct TFSLUNInfoList *aLUNInfoList);
int sf_diskSetLUNReadOnly(const char *szDrive, struct TFSLUNReadOnlyInfoList *aLUNReadOnlyInfoList, int32_t bTemp);
int sf_diskOpen(const char *szDrive, const char *szPwd);
int sf_diskOpenAsUser(const char *szDrive, const char *szUser, const char *szPwd);
int sf_diskClose(void);
int sf_diskSetPassword(const char *szNewPwd);
int sf_diskUpdateCDROM(const char *szDrive, const char *szISOFile, void *pCallBack, size_t pCustomData);
int sf_diskUpdateCDROMWithFileHandle(const char *szDrive, size_t hISOFile, void *pCallBack, size_t pCustomData);

int sf_commonAreaReadBuffer(const char *szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);
int sf_commonAreaWriteBuffer(const char *szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);

int sf_getCapacity(const char *szRootDir, int64_t *nTotalSize, int64_t *nFreeSize);
int sf_format(const char *szRootDir);

int sf_newDir(const char *szDir, ...);
int sf_removeDir(const char *szDir, ...);

int sf_create(const char *szFileName, ...);
int sf_openReadOnly(const char *szFileName, ...);
int sf_open(const char *szFileName, ...);
int sf_openW(const uint16_t *szFileName, ...);
int sf_openAsDir(const char *szDirName, ...);
int sf_close(int fd);
int sf_delete(const char *szFileName);
int sf_rename(const char *szOldName, const char *szNewName);
uint32_t sf_getAttr(int fd);
uint32_t sf_getAttrEx(const char *szFileName);
size_t sf_seek(int fd, ssize_t i_pos, int nMode);
uint32_t sf_seek32(int fd, int32_t i_pos, int nMode);
int64_t sf_seek64(int fd, int64_t i_pos, int nMode);
uint32_t sf_read(int fd, uint8_t *p_buffer, uint32_t i_len);
int sf_readv(int fd, const struct iovec *p_iovec, int i_blocks);
uint32_t sf_write(int fd, const uint8_t *p_buffer, uint32_t i_len);
int64_t sf_getSize(int fd);
int sf_setSize(int fd, int64_t nSize);
int sf_getTime(int fd, int64_t *nCreateTime, int64_t *nModifyTime, int64_t *nAccessTime);
int sf_setTime(int fd, int64_t *nCreateTime, int64_t *nModifyTime, int64_t *nAccessTime);
int sf_findDirFile(const char *path, const char *file, char *filename);
int sf_setFileListSeparators(const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);
int32_t sf_getFileList(const char *path, char *szFileList, uint32_t i_len);
int32_t sf_getFileListW(const uint16_t *path, uint16_t *szFileList, uint32_t i_len);
int32_t sf_getFileListEx(const char *path, char **szFileList, int32_t *nCount);
int32_t sf_getFileListExW(const uint16_t *path, uint16_t **szFileList, int32_t *nCount);
int sf_logToTemp(const char *szLog);
int32_t sf_setLogFunc(void *pFunc);
uint32_t sf_getLastError(void);

// Utility functions
const char* getErrorName(int code);

#ifndef SF_NO_WRAP
#define SFDiskSetDriverMode            sf_diskSetDriverMode
#define SFDiskGetCount                 sf_diskGetCount
#define SFDiskGetCountByID             sf_diskGetCountByID
#define SFDiskSetUSBTransHelper        sf_diskSetUSBTransHelper
#define SFDiskGetDrives                sf_diskGetDrives
#define SFDiskGetConnectionAddress     sf_diskGetConnectionAddress
#define SFDiskGetSN                    sf_diskGetSN
#define SFDiskGetCapacity              sf_diskGetCapacity
#define SFDiskGetLUNInfoList           sf_diskGetLUNInfoList
#define SFDiskSetLUNReadOnly           sf_diskSetLUNReadOnly
#define SFDiskOpen                     sf_diskOpen
#define SFDiskOpenAsUser               sf_diskOpenAsUser
#define SFDiskClose                    sf_diskClose
#define SFDiskSetPassword              sf_diskSetPassword
#define SFDiskUpdateCDROM              sf_diskUpdateCDROM
#define SFDiskUpdateCDROMWithFileHandle sf_diskUpdateCDROMWithFileHandle
#define SFCommonAreaReadBuffer         sf_commonAreaReadBuffer
#define SFCommonAreaWriteBuffer        sf_commonAreaWriteBuffer
#define SFGetCapacity                  sf_getCapacity
#define SFFormat                       sf_format
#define SFNewDir                       sf_newDir
#define SFRemoveDir                    sf_removeDir
#define SFCreate                       sf_create
#define SFOpenReadOnly                 sf_openReadOnly
#define SFOpen                         sf_open
#define SFOpenW                        sf_openW
#define SFOpenAsDir                    sf_openAsDir
#define SFClose                        sf_close
#define SFDelete                       sf_delete
#define SFRename                       sf_rename
#define SFGetAttr                      sf_getAttr
#define SFGetAttrEx                    sf_getAttrEx
#define SFSeek                         sf_seek
#define SFSeek32                       sf_seek32
#define SFSeek64                       sf_seek64
#define SFRead                         sf_read
#define SFReadv                        sf_readv
#define SFWrite                        sf_write
#define SFGetSize                      sf_getSize
#define SFSetSize                      sf_setSize
#define SFGetTime                      sf_getTime
#define SFSetTime                      sf_setTime
#define SFFindDirFile                  sf_findDirFile
#define SFSetFileListSeparators        sf_setFileListSeparators
#define SFGetFileList                  sf_getFileList
#define SFGetFileListW                 sf_getFileListW
#define SFGetFileListEx                sf_getFileListEx
#define SFGetFileListExW               sf_getFileListExW
#define SFLogToTemp                    sf_logToTemp
#define SFSetLogFunc                   sf_setLogFunc
#define SFGetLastError                 sf_getLastError
#endif

#ifdef __cplusplus
}
#endif

#endif // SF_API_H
