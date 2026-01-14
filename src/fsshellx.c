/*****************************************************************************
 * fsshellx.c: FSShell Extended C implementation
 * Wraps SH* functions with singleton handle management and auto-initialization
 *****************************************************************************/

#include "fsshellx.h"
#include "wstring.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <wchar.h>
#include <locale.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
static CRITICAL_SECTION g_handle_cs;
static volatile LONG g_init_count = 0;
static BOOL g_cs_initialized = FALSE;
#else
#include <pthread.h>
static pthread_mutex_t g_handle_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_init_count = 0;
#endif

/* Singleton SHHandle management */
static TFSHandle g_sh_handle = 0;

/* Buffer size for stack-allocated path strings */
#define TPATH_BUF_DEFAULT 260

/* Helper functions for string conversion */
static size_t ascii_to_wide_len(const char* ascii) {
    if (!ascii) return 0;
    return strlen(ascii);
}

static void ascii_to_wide(const char* ascii, wchar_t* wide, size_t max_len) {
    if (!ascii || !wide || max_len == 0) {
        if (wide && max_len > 0) {
            wide[0] = 0;
        }
        return;
    }
    
#ifdef _WIN32
    size_t len = strlen(ascii);
    if (len >= max_len) len = max_len - 1;
    for (size_t i = 0; i < len; i++) {
        wide[i] = (wchar_t)(unsigned char)ascii[i];
    }
    wide[len] = 0;
#else
    /* On Linux, PTChar might be wchar_t but we need uint16_t for the library */
    /* Convert ASCII to uint16_t wide string */
    size_t i = 0;
    while (ascii[i] != 0 && i < max_len - 1) {
        wide[i] = (wchar_t)(unsigned char)ascii[i];
        i++;
    }
    wide[i] = 0;
#endif
}

static void wide_to_ascii(const wchar_t* wide, char* ascii, size_t max_len) {
    if (!wide || !ascii || max_len == 0) {
        if (ascii && max_len > 0) {
            ascii[0] = 0;
        }
        return;
    }
    
    size_t i = 0;
    while (wide[i] != 0 && i < max_len - 1) {
        if (wide[i] > 127) {
            /* Non-ASCII character - use '?' as fallback */
            ascii[i] = '?';
        } else {
            ascii[i] = (char)wide[i];
        }
        i++;
    }
    ascii[i] = 0;
}

/* Convert wchar_t* to PTChar, using stack buffer if possible, malloc if needed.
 * Returns pointer to converted string (either stack buffer or malloc'd).
 * Caller must free if return value != stack_buf && return value != wcs.
 */
static PTChar wcs2tcs(const wchar_t* wcs, TChar* stack_buf, size_t buf_size) {
    if (!wcs) {
        if (stack_buf && buf_size > 0) stack_buf[0] = 0;
        return stack_buf;
    }
    
#if FS_WIDECHAR
    /* PTChar is wchar_t* - return wcs directly (no conversion needed) */
    return (PTChar)wcs;
#else
    /* PTChar is char* - convert wide to multi-byte (MBCS/UTF-8) */
    size_t needed_len;
    
#ifdef _WIN32
    /* On Windows, use WideCharToMultiByte to get accurate size */
    int mb_len = WideCharToMultiByte(CP_UTF8, 0, wcs, -1, NULL, 0, NULL, NULL);
    if (mb_len <= 0) {
        /* Conversion failed, estimate worst case (4 bytes per wchar) */
        needed_len = wcslen(wcs) * 4 + 1;
    } else {
        needed_len = (size_t)mb_len;
    }
#else
    /* On Linux, use wcstombs with NULL buffer to get needed size */
    size_t wcs_len = wcslen(wcs);
    needed_len = wcstombs(NULL, wcs, 0);
    if (needed_len == (size_t)-1) {
        /* Conversion failed, estimate worst case (MB_CUR_MAX bytes per wchar) */
        needed_len = wcs_len * MB_CUR_MAX + 1;
    } else {
        needed_len++; /* Add null terminator */
    }
#endif
    
    if (needed_len <= buf_size && stack_buf) {
        /* Use stack buffer */
#ifdef _WIN32
        int result = WideCharToMultiByte(CP_UTF8, 0, wcs, -1, (char*)stack_buf, (int)buf_size, NULL, NULL);
        if (result <= 0) {
            /* Fallback to simple conversion */
            wide_to_ascii(wcs, (char*)stack_buf, buf_size);
        }
#else
        size_t result = wcstombs((char*)stack_buf, wcs, buf_size - 1);
        if (result == (size_t)-1) {
            /* Fallback to simple conversion */
            wide_to_ascii(wcs, (char*)stack_buf, buf_size);
        } else {
            ((char*)stack_buf)[result] = 0;
        }
#endif
        return stack_buf;
    } else {
        /* Need malloc */
        PTChar result = (PTChar)malloc(needed_len * sizeof(TChar));
        if (!result) return NULL;
#ifdef _WIN32
        int conv_result = WideCharToMultiByte(CP_UTF8, 0, wcs, -1, (char*)result, (int)needed_len, NULL, NULL);
        if (conv_result <= 0) {
            /* Fallback to simple conversion */
            wide_to_ascii(wcs, (char*)result, needed_len);
        }
#else
        size_t conv_result = wcstombs((char*)result, wcs, needed_len - 1);
        if (conv_result == (size_t)-1) {
            /* Fallback to simple conversion */
            wide_to_ascii(wcs, (char*)result, needed_len);
        } else {
            ((char*)result)[conv_result] = 0;
        }
#endif
        return result;
    }
#endif
}

/* Convert MBCS/UTF-8 char* to PTChar, using stack buffer if possible, malloc if needed.
 * Returns pointer to converted string (either stack buffer or malloc'd).
 * Caller must free if return value != stack_buf && return value != mbcs.
 */
static PTChar mbcs2tcs(const char* mbcs, TChar* stack_buf, size_t buf_size) {
    if (!mbcs) {
        if (stack_buf && buf_size > 0) stack_buf[0] = 0;
        return stack_buf;
    }
    
#if FS_WIDECHAR
    /* PTChar is wchar_t* - convert MBCS to wide */
    size_t mbcs_len = strlen(mbcs);
#ifdef _WIN32
    /* On Windows, use MultiByteToWideChar for UTF-8 */
    int needed_wchars = MultiByteToWideChar(CP_UTF8, 0, mbcs, -1, NULL, 0);
    if (needed_wchars <= 0) {
        /* Conversion failed, fallback to simple conversion */
        needed_wchars = (int)mbcs_len + 1;
    }
    
    if ((size_t)needed_wchars <= buf_size && stack_buf) {
        /* Use stack buffer */
        int result = MultiByteToWideChar(CP_UTF8, 0, mbcs, -1, (wchar_t*)stack_buf, (int)buf_size);
        if (result <= 0) {
            /* Fallback to simple conversion */
            ascii_to_wide(mbcs, (wchar_t*)stack_buf, buf_size);
        }
        return stack_buf;
    } else {
        /* Need malloc */
        PTChar result = (PTChar)malloc(needed_wchars * sizeof(TChar));
        if (!result) return NULL;
        int conv_result = MultiByteToWideChar(CP_UTF8, 0, mbcs, -1, (wchar_t*)result, needed_wchars);
        if (conv_result <= 0) {
            /* Fallback to simple conversion */
            ascii_to_wide(mbcs, (wchar_t*)result, needed_wchars);
        }
        return result;
    }
#else
    /* On Linux, use mbstowcs */
    size_t needed_wchars = mbstowcs(NULL, mbcs, 0);
    if (needed_wchars == (size_t)-1) {
        /* Conversion failed, estimate size */
        needed_wchars = mbcs_len + 1;
    } else {
        needed_wchars++; /* Add null terminator */
    }
    
    if (needed_wchars <= buf_size && stack_buf) {
        /* Use stack buffer */
        size_t result = mbstowcs((wchar_t*)stack_buf, mbcs, buf_size - 1);
        if (result == (size_t)-1) {
            /* Fallback to simple conversion */
            ascii_to_wide(mbcs, (wchar_t*)stack_buf, buf_size);
        } else {
            ((wchar_t*)stack_buf)[result] = 0;
        }
        return stack_buf;
    } else {
        /* Need malloc */
        PTChar result = (PTChar)malloc(needed_wchars * sizeof(TChar));
        if (!result) return NULL;
        size_t conv_result = mbstowcs((wchar_t*)result, mbcs, needed_wchars - 1);
        if (conv_result == (size_t)-1) {
            /* Fallback to simple conversion */
            ascii_to_wide(mbcs, (wchar_t*)result, needed_wchars);
        } else {
            ((wchar_t*)result)[conv_result] = 0;
        }
        return result;
    }
#endif
#else
    /* PTChar is char* - return mbcs directly (no conversion needed) */
    return (PTChar)mbcs;
#endif
}

/* Initialize singleton handle */
TFSHandle shx_init(void) {
#ifdef _WIN32
    if (!g_cs_initialized) {
        InitializeCriticalSection(&g_handle_cs);
        g_cs_initialized = TRUE;
    }
    EnterCriticalSection(&g_handle_cs);
    if (g_sh_handle == 0) {
        g_sh_handle = SHInit();
        if (g_sh_handle != 0) {
            InterlockedExchangeAdd(&g_init_count, 1);
        }
    } else {
        InterlockedExchangeAdd(&g_init_count, 1);
    }
    TFSHandle result = g_sh_handle;
    LeaveCriticalSection(&g_handle_cs);
    return result;
#else
    pthread_mutex_lock(&g_handle_mutex);
    if (g_sh_handle == 0) {
        g_sh_handle = SHInit();
        if (g_sh_handle != 0) {
            __atomic_add_fetch(&g_init_count, 1, __ATOMIC_RELAXED);
        }
    } else {
        __atomic_add_fetch(&g_init_count, 1, __ATOMIC_RELAXED);
    }
    TFSHandle result = g_sh_handle;
    pthread_mutex_unlock(&g_handle_mutex);
    return result;
#endif
}

/* Unit (finalize) singleton handle */
BOOL shx_uninit(void) {
#ifdef _WIN32
    EnterCriticalSection(&g_handle_cs);
    LONG count = InterlockedDecrement(&g_init_count);
    BOOL result = FALSE;
    if (count == 0 && g_sh_handle != 0) {
        result = SHFinal(g_sh_handle);
        g_sh_handle = 0;
    } else if (count < 0) {
        InterlockedExchangeAdd(&g_init_count, 1); /* Restore count */
    }
    LeaveCriticalSection(&g_handle_cs);
    return result;
#else
    pthread_mutex_lock(&g_handle_mutex);
    int count = __atomic_sub_fetch(&g_init_count, 1, __ATOMIC_RELAXED);
    BOOL result = FALSE;
    if (count == 0 && g_sh_handle != 0) {
        result = SHFinal(g_sh_handle);
        g_sh_handle = 0;
    } else if (count < 0) {
        __atomic_add_fetch(&g_init_count, 1, __ATOMIC_RELAXED); /* Restore count */
    }
    pthread_mutex_unlock(&g_handle_mutex);
    return result;
#endif
}

/* Get current handle (without initializing) */
TFSHandle shx_get_handle(void) {
    return g_sh_handle;
}

/* Non-string functions */
BOOL shx_set_kernel_file(const char* sKernel) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetKernelFile(sKernel);
}

DWORD shx_get_last_error(void) {
    TFSHandle h = shx_get_handle();
    if (h == 0) return 0;
    return SHGetLastError(h);
}

DWORD shx_get_drive_speed(const char* szDriveName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return SPEED_ERROR_DEVICE;
    return SHGetDriveSpeed(h, szDriveName);
}

BOOL shx_get_drive_list(char* sDriveList) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetDriveList(h, sDriveList);
}

BOOL shx_get_drive_list_ex(char* sDriveList, DWORD nBaseSectorOffset) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetDriveListEx(h, sDriveList, nBaseSectorOffset);
}

/* Note: SHSetDriveList may not be available in all library versions */
#ifdef SH_SET_DRIVE_LIST_AVAILABLE
BOOL shx_set_drive_list(const char* sDriveNameList) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetDriveList(h, sDriveNameList);
}
#else
BOOL shx_set_drive_list(const char* sDriveNameList) {
    (void)sDriveNameList; /* Unused */
    return FALSE; /* Function not available */
}
#endif

BOOL shx_set_drive_speed_detect(BOOL bEnable) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetDriveSpeedDetect(h, bEnable);
}

BOOL shx_set_read_speed(DWORD nPerBytes, DWORD nWaitMSC) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetReadSpeed(h, nPerBytes, nWaitMSC);
}

BOOL shx_set_write_speed(DWORD nPerBytes, DWORD nWaitMSC) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetWriteSpeed(h, nPerBytes, nWaitMSC);
}

DWORD shx_get_max_trans_size(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetMaxTransSize(h);
}

BOOL shx_set_max_trans_size(DWORD nBytes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetMaxTransSize(h, nBytes);
}

DWORD shx_get_parameter(const char* szParameter, DWORD nLength) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetParameter(h, szParameter, nLength);
}

BOOL shx_set_parameter(const char* szParameter) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetParameter(h, szParameter);
}

BOOL shx_get_drive_device_connection_address(const char* szDriveName, DWORD* nBusNum, DWORD* nDevAddr) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetDriveDeviceConnectionAddress(h, szDriveName, nBusNum, nDevAddr);
}

DWORD shx_get_sector_len_common_area(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetSectorLenCommonArea(h);
}

DWORD shx_get_sector_count_common_area(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetSectorCountCommonArea(h);
}

BOOL shx_read_sectors_common_area(DWORD nBeginLBA, DWORD nLength, UINT8* Buf) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHReadSectorsCommonArea(h, nBeginLBA, nLength, Buf);
}

BOOL shx_write_sectors_common_area(DWORD nBeginLBA, DWORD nLength, const UINT8* Buf) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHWriteSectorsCommonArea(h, nBeginLBA, nLength, Buf);
}

BOOL shx_set_security_layer(PSHSecurityLayerRec SecurityLayerRec) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetSecurityLayer(h, SecurityLayerRec);
}

BOOL shx_load_drive(char cDrive) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLoadDrive(h, cDrive);
}

BOOL shx_load_drive_ex(char cDrive, UINT nBaseSectorOffset) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLoadDriveEx(h, cDrive, nBaseSectorOffset);
}

BOOL shx_unload_drive(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUnLoadDrive(h);
}

BOOL shx_load_fs(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLoadFS(h);
}

BOOL shx_load_fs_ex(BOOL bAutoFix) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLoadFSEx(h, bAutoFix);
}

BOOL shx_unload_fs(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUnLoadFS(h);
}

/* Functions with const char* parameters (ASCII only, no _w versions needed) */

BOOL shx_open_as_user(char cDrive, const char* sUser, const char* sPwd) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpenAsUser(h, cDrive, sUser, sPwd);
}

BOOL shx_open_as_user_ex(char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpenAsUserEx(h, cDrive, sUser, sPwd, nBaseSectorOffset);
}

BOOL shx_open_as_user_ex2(char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpenAsUserEx2(h, cDrive, sUser, sPwd, nBaseSectorOffset, bAutoFix);
}

BOOL shx_open(char cDrive, const char* sPwd) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpen(h, cDrive, sPwd);
}

BOOL shx_open_ex(char cDrive, const char* sPwd, UINT nBaseSectorOffset) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpenEx(h, cDrive, sPwd, nBaseSectorOffset);
}

BOOL shx_open_ex2(char cDrive, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHOpenEx2(h, cDrive, sPwd, nBaseSectorOffset, bAutoFix);
}

BOOL shx_close(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHClose(h);
}

BOOL shx_flush_buffers(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFlushBuffers(h);
}

BOOL shx_change_pwd(const char* sNewPwd) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHChangePwd(h, sNewPwd);
}

BOOL shx_get_mounted_id_list(char* sIDList) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetMountedIDList(h, sIDList);
}

BOOL shx_format(const char* sID, BOOL bQuick) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFormat(h, sID, bQuick);
}

BOOL shx_format_ex(const char* sID, BOOL bQuick, BOOL bSupportCheck) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFormatEx(h, sID, bQuick, bSupportCheck);
}

#ifdef SH_FORMAT_EX2_AVAILABLE
BOOL shx_format_ex2(const char* sID, UINT nSectorNumOfCluster, UINT nSectorNumOfClusterAttrMetaFlows, BOOL bQuick, BOOL bSupportCheck) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFormatEx2(h, sID, nSectorNumOfCluster, nSectorNumOfClusterAttrMetaFlows, bQuick, bSupportCheck);
}
#endif

BOOL shx_get_device_serial_number(char* sDeviceSerialNumber) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetDeviceSerialNumber(h, sDeviceSerialNumber);
}

BOOL shx_update_cdrom(const char* sISOFile, void* pCallBack, UINT nCustomData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUpdateCDROM(h, sISOFile, pCallBack, nCustomData);
}

#ifdef SH_UPDATE_CDROM_WITH_FILE_AVAILABLE
BOOL shx_update_cdrom_with_file_handle(TFSHandle hISOFile, void* pCallBack, UINT nCustomData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUpdateCDROMWithFileHandle(h, hISOFile, pCallBack, nCustomData);
}

BOOL shx_update_cdrom_with_file_vfs(PFSFile_VFS vISOFileVFS, void* pCallBack, UINT nCustomData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUpdateCDROMWithFileVFS(h, vISOFileVFS, pCallBack, nCustomData);
}
#endif

BOOL shx_update_cdrom2(const UINT8* pISOFileData, UINT nLen, void* pCallBack, UINT nCustomData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHUpdateCDROM2(h, pISOFileData, nLen, pCallBack, nCustomData);
}

UINT32 shx_get_device_total_size(INT32* pSizeHigh) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetDeviceTotalSize(h, pSizeHigh);
}

BOOL shx_get_device_lun_info_list(TFSLUNInfoList* aLUNInfoList) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetDeviceLUNInfoList(h, aLUNInfoList);
}

BOOL shx_set_device_lun_read_only(const TFSLUNReadOnlyInfoList* aLUNReadOnlyInfoList, BOOL bTemp) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetDeviceLUNReadOnly(h, aLUNReadOnlyInfoList, bTemp);
}

BOOL shx_get_user_list(char* szUserList, DWORD* dwValueLen) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetUserList(h, szUserList, dwValueLen);
}

BOOL shx_get_user_name(char* szUserName, DWORD* dwValueLen) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetUserName(h, szUserName, dwValueLen);
}

BOOL shx_logon_user(const char* sUser, const char* sPwd) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLogonUser(h, sUser, sPwd);
}

BOOL shx_logout_user(void) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHLogoutUser(h);
}

BOOL shx_is_system_user(const char* sUser) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHIsSystemUser(h, sUser);
}

BOOL shx_is_administrator(const char* sUser) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHIsAdministrator(h, sUser);
}

BOOL shx_create_user(const char* sUser, const char* sPwd) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHCreateUser(h, sUser, sPwd);
}

BOOL shx_delete_user(const char* sUser) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHDeleteUser(h, sUser);
}

BOOL shx_get_user_property(const char* sUser, const char* sPropertyName, char* sPropertyValue, DWORD* dwValueLen) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetUserProperty(h, sUser, sPropertyName, sPropertyValue, dwValueLen);
}

BOOL shx_set_user_property(const char* sUser, const char* sProperty) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetUserProperty(h, sUser, sProperty);
}

BOOL shx_get_user_policy(const char* sUser, const char* sPolicyName, char* sPolicyValue, DWORD* dwValueLen) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetUserPolicy(h, sUser, sPolicyName, sPolicyValue, dwValueLen);
}

BOOL shx_set_user_policy(const char* sUser, const char* sPolicy) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetUserPolicy(h, sUser, sPolicy);
}

/* File operations with PTChar */
TFSHandle shx_find_first_file_w(const wchar_t* lpFileName, TFSFindData* lpFindFileData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSHandle result = SHFindFirstFile(h, path_tcs, lpFindFileData);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

TFSHandle shx_find_first_file(const char* lpFileName, TFSFindData* lpFindFileData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSHandle result = SHFindFirstFile(h, path_tcs, lpFindFileData);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

#ifdef SH_FIND_FIRST_FILE2_AVAILABLE
TFSHandle shx_find_first_file2_w(const wchar_t* lpFileName, UINT32 uTargetAttr, TFSFindData* lpFindFileData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSHandle result = SHFindFirstFile2(h, path_tcs, uTargetAttr, lpFindFileData);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}
#endif

#ifdef SH_FIND_FIRST_FILE2_AVAILABLE
TFSHandle shx_find_first_file2(const char* lpFileName, UINT32 uTargetAttr, TFSFindData* lpFindFileData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSHandle result = SHFindFirstFile2(h, path_tcs, uTargetAttr, lpFindFileData);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}
#endif

BOOL shx_find_next_file(TFSFileHandle hFindFile, TFSFindData* lpFindFileData) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFindNextFile(h, hFindFile, lpFindFileData);
}

BOOL shx_find_close(TFSFileHandle hFindFile) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFindClose(h, hFindFile);
}

BOOL shx_get_disk_free_space_w(const wchar_t* lpRootPathName, DWORD* lpSectorsPerCluster, DWORD* lpBytesPerSector, DWORD* lpNumberOfFreeClusters, DWORD* lpTotalNumberOfClusters) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpRootPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHGetDiskFreeSpace(h, path_tcs, lpSectorsPerCluster, lpBytesPerSector, lpNumberOfFreeClusters, lpTotalNumberOfClusters);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpRootPathName)
        free(path_tcs);
    
    return result;
}

BOOL shx_get_disk_free_space(const char* lpRootPathName, DWORD* lpSectorsPerCluster, DWORD* lpBytesPerSector, DWORD* lpNumberOfFreeClusters, DWORD* lpTotalNumberOfClusters) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpRootPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHGetDiskFreeSpace(h, path_tcs, lpSectorsPerCluster, lpBytesPerSector, lpNumberOfFreeClusters, lpTotalNumberOfClusters);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpRootPathName)
        free(path_tcs);
    
    return result;
}

BOOL shx_get_disk_free_space_ex_w(const wchar_t* lpDirectoryName, TLargeInteger* lpFreeBytesAvailableToCaller, TLargeInteger* lpTotalNumberOfBytes, TLargeInteger* lpTotalNumberOfFreeBytes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpDirectoryName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHGetDiskFreeSpaceEx(h, path_tcs, lpFreeBytesAvailableToCaller, lpTotalNumberOfBytes, lpTotalNumberOfFreeBytes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpDirectoryName)
        free(path_tcs);
    
    return result;
}

BOOL shx_get_disk_free_space_ex(const char* lpDirectoryName, TLargeInteger* lpFreeBytesAvailableToCaller, TLargeInteger* lpTotalNumberOfBytes, TLargeInteger* lpTotalNumberOfFreeBytes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpDirectoryName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHGetDiskFreeSpaceEx(h, path_tcs, lpFreeBytesAvailableToCaller, lpTotalNumberOfBytes, lpTotalNumberOfFreeBytes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpDirectoryName)
        free(path_tcs);
    
    return result;
}

TFSFileHandle shx_create_file_w(const wchar_t* lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, PFSSecurityAttributes lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, TFSFileHandle hTemplateFile) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSFileHandle result = SHCreateFile(h, path_tcs, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

TFSFileHandle shx_create_file(const char* lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, PFSSecurityAttributes lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, TFSFileHandle hTemplateFile) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return 0;
    
    TFSFileHandle result = SHCreateFile(h, path_tcs, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

BOOL shx_delete_file_w(const wchar_t* lpFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHDeleteFile(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

BOOL shx_delete_file(const char* lpFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHDeleteFile(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

BOOL shx_move_file_w(const wchar_t* lpExistingFileName, const wchar_t* lpNewFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path1_tbuf[TPATH_BUF_DEFAULT] = {0};
    TChar path2_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path1_tcs = wcs2tcs(lpExistingFileName, path1_tbuf, TPATH_BUF_DEFAULT);
    PTChar path2_tcs = wcs2tcs(lpNewFileName, path2_tbuf, TPATH_BUF_DEFAULT);
    if (!path1_tcs || !path2_tcs) {
        if (path1_tcs != path1_tbuf && path1_tcs != (PTChar)lpExistingFileName)
            free(path1_tcs);
        if (path2_tcs != path2_tbuf && path2_tcs != (PTChar)lpNewFileName)
            free(path2_tcs);
        return FALSE;
    }
    
    BOOL result = SHMoveFile(h, path1_tcs, path2_tcs);
    
    if (path1_tcs != path1_tbuf && path1_tcs != (PTChar)lpExistingFileName)
        free(path1_tcs);
    if (path2_tcs != path2_tbuf && path2_tcs != (PTChar)lpNewFileName)
        free(path2_tcs);
    
    return result;
}

BOOL shx_move_file(const char* lpExistingFileName, const char* lpNewFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path1_tbuf[TPATH_BUF_DEFAULT] = {0};
    TChar path2_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path1_tcs = mbcs2tcs(lpExistingFileName, path1_tbuf, TPATH_BUF_DEFAULT);
    PTChar path2_tcs = mbcs2tcs(lpNewFileName, path2_tbuf, TPATH_BUF_DEFAULT);
    if (!path1_tcs || !path2_tcs) {
        if (path1_tcs != path1_tbuf && path1_tcs != (PTChar)lpExistingFileName)
            free(path1_tcs);
        if (path2_tcs != path2_tbuf && path2_tcs != (PTChar)lpNewFileName)
            free(path2_tcs);
        return FALSE;
    }
    
    BOOL result = SHMoveFile(h, path1_tcs, path2_tcs);
    
    if (path1_tcs != path1_tbuf && path1_tcs != (PTChar)lpExistingFileName)
        free(path1_tcs);
    if (path2_tcs != path2_tbuf && path2_tcs != (PTChar)lpNewFileName)
        free(path2_tcs);
    
    return result;
}

BOOL shx_write_file(TFSFileHandle hFile, const void* Buffer, DWORD nNumberOfBytesToWrite, DWORD* lpNumberOfBytesWritten, PFSOverlapped lpOverlapped) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHWriteFile(h, hFile, Buffer, nNumberOfBytesToWrite, lpNumberOfBytesWritten, lpOverlapped);
}

BOOL shx_read_file(TFSFileHandle hFile, void* Buffer, DWORD nNumberOfBytesToRead, DWORD* lpNumberOfBytesRead, PFSOverlapped lpOverlapped) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHReadFile(h, hFile, Buffer, nNumberOfBytesToRead, lpNumberOfBytesRead, lpOverlapped);
}

BOOL shx_flush_file_buffers(TFSFileHandle hFile) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHFlushFileBuffers(h, hFile);
}

DWORD shx_get_file_attributes_w(const wchar_t* lpFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return INVALID_FILE_ATTRIBUTES;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return INVALID_FILE_ATTRIBUTES;
    
    DWORD result = SHGetFileAttributes(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

DWORD shx_get_file_attributes(const char* lpFileName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return INVALID_FILE_ATTRIBUTES;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return INVALID_FILE_ATTRIBUTES;
    
    DWORD result = SHGetFileAttributes(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

BOOL shx_set_file_attributes_w(const wchar_t* lpFileName, DWORD dwFileAttributes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHSetFileAttributes(h, path_tcs, dwFileAttributes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

BOOL shx_set_file_attributes(const char* lpFileName, DWORD dwFileAttributes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpFileName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHSetFileAttributes(h, path_tcs, dwFileAttributes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpFileName)
        free(path_tcs);
    
    return result;
}

#ifdef SH_SET_FILE_ATTRIBUTES_BY_HANDLE_AVAILABLE
BOOL shx_set_file_attributes_by_handle(TFSHandle hFile, DWORD dwFileAttributes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetFileAttributesByHandle(h, hFile, dwFileAttributes);
}
#endif

BOOL shx_get_file_information_by_handle(TFSHandle hFile, TFSByHandleFileInformation* lpFileInformation) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetFileInformationByHandle(h, hFile, lpFileInformation);
}

DWORD shx_get_file_size(TFSFileHandle hFile, void* lpFileSizeHigh) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHGetFileSize(h, hFile, lpFileSizeHigh);
}

BOOL shx_get_file_time(TFSFileHandle hFile, PFSFileTime lpCreationTime, PFSFileTime lpLastAccessTime, PFSFileTime lpLastWriteTime) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHGetFileTime(h, hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime);
}

BOOL shx_set_file_time(TFSFileHandle hFile, const PFSFileTime lpCreationTime, const PFSFileTime lpLastAccessTime, const PFSFileTime lpLastWriteTime) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetFileTime(h, hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime);
}

BOOL shx_set_end_of_file(TFSFileHandle hFile) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHSetEndOfFile(h, hFile);
}

DWORD shx_set_file_pointer(TFSFileHandle hFile, LongInt lDistanceToMove, void* lpDistanceToMoveHigh, DWORD dwMoveMethod) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return 0;
    return SHSetFilePointer(h, hFile, lDistanceToMove, lpDistanceToMoveHigh, dwMoveMethod);
}

BOOL shx_close_handle(TFSHandle hObject) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    return SHCloseHandle(h, hObject);
}

BOOL shx_create_directory_w(const wchar_t* lpPathName, PFSSecurityAttributes lpSecurityAttributes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHCreateDirectory(h, path_tcs, lpSecurityAttributes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpPathName)
        free(path_tcs);
    
    return result;
}

BOOL shx_create_directory(const char* lpPathName, PFSSecurityAttributes lpSecurityAttributes) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHCreateDirectory(h, path_tcs, lpSecurityAttributes);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpPathName)
        free(path_tcs);
    
    return result;
}

BOOL shx_remove_directory_w(const wchar_t* lpPathName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = wcs2tcs(lpPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHRemoveDirectory(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpPathName)
        free(path_tcs);
    
    return result;
}

BOOL shx_remove_directory(const char* lpPathName) {
    TFSHandle h = shx_ensure_init();
    if (h == 0) return FALSE;
    
    TChar path_tbuf[TPATH_BUF_DEFAULT] = {0};
    PTChar path_tcs = mbcs2tcs(lpPathName, path_tbuf, TPATH_BUF_DEFAULT);
    if (!path_tcs) return FALSE;
    
    BOOL result = SHRemoveDirectory(h, path_tcs);
    
    if (path_tcs != path_tbuf && path_tcs != (PTChar)lpPathName)
        free(path_tcs);
    
    return result;
}
