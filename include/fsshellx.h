/*****************************************************************************
 * fsshellx.h: FSShell Extended C interface with singleton handle management
 * Wraps SH* functions with shx_* functions that auto-manage SHHandle
 * Only functions with PTChar parameters have _w (wide) versions
 * Default (no suffix) versions use ASCII/UTF-8
 *****************************************************************************/
#ifndef FS_SHELL_X_H
#define FS_SHELL_X_H

#include "fsshell.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Singleton handle management */
TFSHandle shx_init(void);
BOOL shx_uninit(void);
TFSHandle shx_get_handle(void);

/* Helper to ensure handle is initialized */
static inline TFSHandle shx_ensure_init(void) {
    TFSHandle h = shx_get_handle();
    if (h == 0) {
        h = shx_init();
    }
    return h;
}

/* Non-string functions (no W/A variants needed) */
BOOL shx_set_kernel_file(const char* sKernel);
DWORD shx_get_last_error(void);
DWORD shx_get_drive_speed(const char* szDriveName);
BOOL shx_get_drive_list(char* sDriveList);
BOOL shx_get_drive_list_ex(char* sDriveList, DWORD nBaseSectorOffset);
/* Note: SHSetDriveList may not be available in all library versions */
BOOL shx_set_drive_list(const char* sDriveNameList);
BOOL shx_set_drive_speed_detect(BOOL bEnable);
BOOL shx_set_read_speed(DWORD nPerBytes, DWORD nWaitMSC);
BOOL shx_set_write_speed(DWORD nPerBytes, DWORD nWaitMSC);
DWORD shx_get_max_trans_size(void);
BOOL shx_set_max_trans_size(DWORD nBytes);
DWORD shx_get_parameter(const char* szParameter, DWORD nLength);
BOOL shx_set_parameter(const char* szParameter);
BOOL shx_get_drive_device_connection_address(const char* szDriveName, DWORD* nBusNum, DWORD* nDevAddr);
DWORD shx_get_sector_len_common_area(void);
DWORD shx_get_sector_count_common_area(void);
BOOL shx_read_sectors_common_area(DWORD nBeginLBA, DWORD nLength, UINT8* Buf);
BOOL shx_write_sectors_common_area(DWORD nBeginLBA, DWORD nLength, const UINT8* Buf);
BOOL shx_set_security_layer(PSHSecurityLayerRec SecurityLayerRec);
BOOL shx_load_drive(char cDrive);
BOOL shx_load_drive_ex(char cDrive, UINT nBaseSectorOffset);
BOOL shx_unload_drive(void);
BOOL shx_load_fs(void);
BOOL shx_load_fs_ex(BOOL bAutoFix);
BOOL shx_unload_fs(void);

/* Functions with const char* parameters (ASCII only, no _w versions needed) */
BOOL shx_open_as_user(char cDrive, const char* sUser, const char* sPwd);
BOOL shx_open_as_user_ex(char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset);
BOOL shx_open_as_user_ex2(char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix);
BOOL shx_open(char cDrive, const char* sPwd);
BOOL shx_open_ex(char cDrive, const char* sPwd, UINT nBaseSectorOffset);
BOOL shx_open_ex2(char cDrive, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix);
BOOL shx_close(void);
BOOL shx_flush_buffers(void);
BOOL shx_change_pwd(const char* sNewPwd);
BOOL shx_get_mounted_id_list(char* sIDList);
BOOL shx_format(const char* sID, BOOL bQuick);
BOOL shx_format_ex(const char* sID, BOOL bQuick, BOOL bSupportCheck);
/* Note: SHFormatEx2 may not be available in all library versions */
#ifdef SH_FORMAT_EX2_AVAILABLE
BOOL shx_format_ex2(const char* sID, UINT nSectorNumOfCluster, UINT nSectorNumOfClusterAttrMetaFlows, BOOL bQuick, BOOL bSupportCheck);
#endif
BOOL shx_get_device_serial_number(char* sDeviceSerialNumber);
BOOL shx_update_cdrom(const char* sISOFile, void* pCallBack, UINT nCustomData);
/* Note: These functions may not be available in all library versions */
#ifdef SH_UPDATE_CDROM_WITH_FILE_AVAILABLE
BOOL shx_update_cdrom_with_file_handle(TFSHandle hISOFile, void* pCallBack, UINT nCustomData);
BOOL shx_update_cdrom_with_file_vfs(PFSFile_VFS vISOFileVFS, void* pCallBack, UINT nCustomData);
#endif
BOOL shx_update_cdrom2(const UINT8* pISOFileData, UINT nLen, void* pCallBack, UINT nCustomData);
UINT32 shx_get_device_total_size(INT32* pSizeHigh);
BOOL shx_get_device_lun_info_list(TFSLUNInfoList* aLUNInfoList);
BOOL shx_set_device_lun_read_only(const TFSLUNReadOnlyInfoList* aLUNReadOnlyInfoList, BOOL bTemp);
BOOL shx_get_user_list(char* szUserList, DWORD* dwValueLen);
BOOL shx_get_user_name(char* szUserName, DWORD* dwValueLen);
BOOL shx_logon_user(const char* sUser, const char* sPwd);
BOOL shx_logout_user(void);
BOOL shx_is_system_user(const char* sUser);
BOOL shx_is_administrator(const char* sUser);
BOOL shx_create_user(const char* sUser, const char* sPwd);
BOOL shx_delete_user(const char* sUser);
BOOL shx_get_user_property(const char* sUser, const char* sPropertyName, char* sPropertyValue, DWORD* dwValueLen);
BOOL shx_set_user_property(const char* sUser, const char* sProperty);
BOOL shx_get_user_policy(const char* sUser, const char* sPolicyName, char* sPolicyValue, DWORD* dwValueLen);
BOOL shx_set_user_policy(const char* sUser, const char* sPolicy);

/* File operations with PTChar parameters - have both default (ASCII) and _w (wide) versions */
TFSHandle shx_find_first_file(const char* lpFileName, TFSFindData* lpFindFileData);
TFSHandle shx_find_first_file_w(const wchar_t* lpFileName, TFSFindData* lpFindFileData);
/* Note: SHFindFirstFile2 may not be available in all library versions */
#ifdef SH_FIND_FIRST_FILE2_AVAILABLE
TFSHandle shx_find_first_file2(const char* lpFileName, UINT32 uTargetAttr, TFSFindData* lpFindFileData);
TFSHandle shx_find_first_file2_w(const wchar_t* lpFileName, UINT32 uTargetAttr, TFSFindData* lpFindFileData);
#endif
BOOL shx_find_next_file(TFSFileHandle hFindFile, TFSFindData* lpFindFileData);
BOOL shx_find_close(TFSFileHandle hFindFile);

BOOL shx_get_disk_free_space(const char* lpRootPathName, DWORD* lpSectorsPerCluster, DWORD* lpBytesPerSector, DWORD* lpNumberOfFreeClusters, DWORD* lpTotalNumberOfClusters);
BOOL shx_get_disk_free_space_w(const wchar_t* lpRootPathName, DWORD* lpSectorsPerCluster, DWORD* lpBytesPerSector, DWORD* lpNumberOfFreeClusters, DWORD* lpTotalNumberOfClusters);
BOOL shx_get_disk_free_space_ex(const char* lpDirectoryName, TLargeInteger* lpFreeBytesAvailableToCaller, TLargeInteger* lpTotalNumberOfBytes, TLargeInteger* lpTotalNumberOfFreeBytes);
BOOL shx_get_disk_free_space_ex_w(const wchar_t* lpDirectoryName, TLargeInteger* lpFreeBytesAvailableToCaller, TLargeInteger* lpTotalNumberOfBytes, TLargeInteger* lpTotalNumberOfFreeBytes);

TFSFileHandle shx_create_file(const char* lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, PFSSecurityAttributes lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, TFSFileHandle hTemplateFile);
TFSFileHandle shx_create_file_w(const wchar_t* lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, PFSSecurityAttributes lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, TFSFileHandle hTemplateFile);
BOOL shx_delete_file(const char* lpFileName);
BOOL shx_delete_file_w(const wchar_t* lpFileName);
BOOL shx_move_file(const char* lpExistingFileName, const char* lpNewFileName);
BOOL shx_move_file_w(const wchar_t* lpExistingFileName, const wchar_t* lpNewFileName);
BOOL shx_write_file(TFSFileHandle hFile, const void* Buffer, DWORD nNumberOfBytesToWrite, DWORD* lpNumberOfBytesWritten, PFSOverlapped lpOverlapped);
BOOL shx_read_file(TFSFileHandle hFile, void* Buffer, DWORD nNumberOfBytesToRead, DWORD* lpNumberOfBytesRead, PFSOverlapped lpOverlapped);
BOOL shx_flush_file_buffers(TFSFileHandle hFile);
DWORD shx_get_file_attributes(const char* lpFileName);
DWORD shx_get_file_attributes_w(const wchar_t* lpFileName);
BOOL shx_set_file_attributes(const char* lpFileName, DWORD dwFileAttributes);
BOOL shx_set_file_attributes_w(const wchar_t* lpFileName, DWORD dwFileAttributes);
/* Note: SHSetFileAttributesByHandle may not be available in all library versions */
#ifdef SH_SET_FILE_ATTRIBUTES_BY_HANDLE_AVAILABLE
BOOL shx_set_file_attributes_by_handle(TFSHandle hFile, DWORD dwFileAttributes);
#endif
BOOL shx_get_file_information_by_handle(TFSHandle hFile, TFSByHandleFileInformation* lpFileInformation);
DWORD shx_get_file_size(TFSFileHandle hFile, void* lpFileSizeHigh);
BOOL shx_get_file_time(TFSFileHandle hFile, PFSFileTime lpCreationTime, PFSFileTime lpLastAccessTime, PFSFileTime lpLastWriteTime);
BOOL shx_set_file_time(TFSFileHandle hFile, const PFSFileTime lpCreationTime, const PFSFileTime lpLastAccessTime, const PFSFileTime lpLastWriteTime);
BOOL shx_set_end_of_file(TFSFileHandle hFile);
DWORD shx_set_file_pointer(TFSFileHandle hFile, LongInt lDistanceToMove, void* lpDistanceToMoveHigh, DWORD dwMoveMethod);
BOOL shx_close_handle(TFSHandle hObject);

BOOL shx_create_directory(const char* lpPathName, PFSSecurityAttributes lpSecurityAttributes);
BOOL shx_create_directory_w(const wchar_t* lpPathName, PFSSecurityAttributes lpSecurityAttributes);
BOOL shx_remove_directory(const char* lpPathName);
BOOL shx_remove_directory_w(const wchar_t* lpPathName);

#ifdef __cplusplus
}
#endif

#endif /* FS_SHELL_X_H */
