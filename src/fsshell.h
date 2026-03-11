/*****************************************************************************
 * fsshelllib.h: FSShellLib C interface
 * Converted from fsshelllib.pas
 *****************************************************************************/
#ifndef FS_SHELL_LIB_H
#define FS_SHELL_LIB_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sys/stat.h>
#include <dlfcn.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Constants */
#define FS_VERSION_16 1
#define FS_VERSION_32 2
#define FS_VERSION_64 3

#if defined(_WIN32) || defined(_WIN64)
  #ifdef _WIN64
    #define FS_VERSION FS_VERSION_64
  #else
    #define FS_VERSION FS_VERSION_32
  #endif
#elif defined(__x86_64__) || defined(__aarch64__) || defined(__mips64__) || defined(__mips64el__) || defined(__ppc64__) || defined(__loongarch64__)
  #define FS_VERSION FS_VERSION_64
#else
  #define FS_VERSION FS_VERSION_32
#endif

#define FS_WIDECHAR 1

#define FS_MAX_PATH 260
#define FS_BUF_LEN 512
#define DS_NAME_LEN 32
#define CLASS_NAME_LEN 256

#define FS_RW_MAX_SECTOR 128

#define SECTOR_SIZE_1M    (2 * 1024)
#define SECTOR_SIZE_32M   (32 * SECTOR_SIZE_1M)
#define SECTOR_SIZE_64M   (2 * SECTOR_SIZE_32M)
#define SECTOR_SIZE_128M  (2 * SECTOR_SIZE_64M)
#define SECTOR_SIZE_256M  (2 * SECTOR_SIZE_128M)
#define SECTOR_SIZE_512M  (2 * SECTOR_SIZE_256M)
#define SECTOR_SIZE_1G    (2 * SECTOR_SIZE_512M)
#define SECTOR_SIZE_2G    (2 * SECTOR_SIZE_1G)
#define SECTOR_SIZE_4G    (2 * SECTOR_SIZE_2G)
#define SECTOR_SIZE_8G    (2 * SECTOR_SIZE_4G)
#define SECTOR_SIZE_16G   (2 * SECTOR_SIZE_8G)
#define SECTOR_SIZE_32G   (2 * SECTOR_SIZE_16G)
#define SECTOR_SIZE_64G   (2 * SECTOR_SIZE_32G)
#define SECTOR_SIZE_128G  (2 * SECTOR_SIZE_64G)
#define SECTOR_SIZE_256G  (2 * SECTOR_SIZE_128G)
#define SECTOR_SIZE_320G  (5 * SECTOR_SIZE_64G)
#define SECTOR_SIZE_512G  (2 * SECTOR_SIZE_256G)

#define KEY_CHAR_ANY_STR   '*'
#define KEY_CHAR_ANY_CHAR  '?'
#define EXT_DELIM   '.'
#ifdef _WIN32
  #define PATH_DELIM  '\\'
  #define DE_PATH_DELIM '/'
#else
  #define PATH_DELIM  '/'
  #define DE_PATH_DELIM '\\'
#endif
#define DRIVE_DELIM ':'

#define PWD_ERROR_MAX_COUNT "PwdErrorMaxCount"
#define PWD_ERROR_CUR_COUNT "PwdErrorCurCount"
#define PWD_ERROR_OPT_VALUE "PwdErrorOptValue"

/* Type definitions */
typedef int8_t INT8;
typedef int16_t INT16;
typedef int32_t INT32;
typedef int64_t INT64;
typedef uint8_t UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef UINT64 UINT_BIG;
typedef UINT8 UINT_SMALL;
typedef UINT16 WORD;
typedef UINT32 DWORD;
typedef DWORD LongWord;
typedef INT32 LongInt;
typedef INT64 LONGLONG;
typedef UINT64 ULONGLONG;

#if (FS_VERSION == FS_VERSION_16)
  typedef INT16 INT;
  typedef UINT16 UINT;
#elif (FS_VERSION == FS_VERSION_32)
  typedef INT32 INT;
  typedef UINT32 UINT;
#elif (FS_VERSION == FS_VERSION_64)
  typedef INT64 INT;
  typedef UINT64 UINT;
#endif

typedef INT32 HResult;
typedef UINT TFSHandle;
typedef TFSHandle TFileHandle;
typedef TFSHandle TFSFileHandle;
typedef TFSHandle TFSFindHandle;
typedef UINT* PUINT;

#ifdef _WIN32
  typedef BOOL BOOL_TYPE;
#else
  typedef int BOOL_TYPE;
#endif
#define BOOL BOOL_TYPE

typedef struct {
  union {
    struct {
      DWORD LowPart;
      DWORD HighPart;
    };
    ULONGLONG QuadPart;
  };
} _ULARGE_INTEGER;

typedef struct {
  union {
    struct {
      DWORD LowPart;
      LongInt HighPart;
    };
    LONGLONG QuadPart;
  };
} _LARGE_INTEGER;

typedef INT64 TLargeInteger;
typedef TLargeInteger* PLargeInteger;
typedef _LARGE_INTEGER LARGE_INTEGER;

typedef struct {
  WORD wYear;
  WORD wMonth;
  WORD wDayOfWeek;
  WORD wDay;
  WORD wHour;
  WORD wMinute;
  WORD wSecond;
  WORD wMilliseconds;
} TFSFileTime;
typedef TFSFileTime* PFSFileTime;

typedef struct {
  DWORD Internal;
  DWORD InternalHigh;
  DWORD Offset;
  DWORD OffsetHigh;
  TFSHandle hEvent;
} _FSOVERLAPPED;
typedef _FSOVERLAPPED TFSOverlapped;
typedef _FSOVERLAPPED FSOVERLAPPED;
typedef TFSOverlapped* PFSOverlapped;

typedef struct {
  DWORD nLength;
  void* lpSecurityDescriptor;
  BOOL bInheritHandle;
} _FSSECURITY_ATTRIBUTES;
typedef _FSSECURITY_ATTRIBUTES TFSSecurityAttributes;
typedef _FSSECURITY_ATTRIBUTES FSSECURITY_ATTRIBUTES;
typedef TFSSecurityAttributes* PFSSecurityAttributes;

typedef struct {
  DWORD dwFileAttributes;
  TFSFileTime ftCreationTime;
  TFSFileTime ftLastAccessTime;
  TFSFileTime ftLastWriteTime;
  DWORD dwVolumeSerialNumber;
  DWORD nFileSizeHigh;
  DWORD nFileSizeLow;
  DWORD nNumberOfLinks;
  DWORD nFileIndexHigh;
  DWORD nFileIndexLow;
} _FSBY_HANDLE_FILE_INFORMATION;
typedef _FSBY_HANDLE_FILE_INFORMATION TFSByHandleFileInformation;
typedef _FSBY_HANDLE_FILE_INFORMATION FSBY_HANDLE_FILE_INFORMATION;
typedef TFSByHandleFileInformation* PFSByHandleFileInformation;

#if FS_WIDECHAR
  typedef wchar_t TChar;
  typedef wchar_t* PTChar;
  typedef wchar_t* TString;
#else
  typedef char TChar;
  typedef char* PTChar;
  typedef char* TString;
#endif

typedef TChar TDataName[FS_MAX_PATH];
typedef TDataName* PDataName;

typedef struct {
  UINT32 iAttribute;
  TFSFileTime ftCreationTime;
  TFSFileTime ftLastAccessTime;
  TFSFileTime ftLastWriteTime;
  DWORD nFileSizeHigh;
  DWORD nFileSizeLow;
  TDataName sName;
} TFSFindData;

/* Device Information */
typedef struct {
  UINT32 m_DevLUN;
  UINT32 m_SysLUN;
  UINT32 m_Type;
  UINT8 m_Path[4];
  UINT32 m_PermReadOnly;
  UINT32 m_TempReadOnly;
  UINT64 m_Size;
  UINT64 m_BuiltInSize;
} TFSLUNInfo;

typedef TFSLUNInfo TFSLUNInfoList[8];

typedef struct {
  UINT32 m_DevLUN;
  BOOL m_ReadOnly;
} TFSLUNReadOnlyInfo;

typedef TFSLUNReadOnlyInfo TFSLUNReadOnlyInfoList[8];

/* Security Layer */
typedef UINT32 (*TslUserLogin)(const char* szUserName, const char* szInputPwd);
typedef UINT32 (*TslGetDiskPwd)(const char* szUserName, char* szFSUDiskPwd, UINT32 nCharCnt, UINT32 nMode);
typedef UINT32 (*TslSetUserPwd)(const char* szUserName, const char* szInputPwd);

typedef struct {
  TslUserLogin slUserLogin;
  TslGetDiskPwd slGetDiskPwd;
  TslSetUserPwd slSetUserPwd;
} TSHSLUserLoginRec;

typedef UINT32 (*TslUserLogout)(const char* szUserName);

typedef struct {
  TslUserLogout slUserLogout;
} TSHSLUserLogoutRec;

typedef BOOL (*TslSystemDataEncrypt)(UINT8* pBuf, UINT32 nLen);
typedef BOOL (*TslSystemDataDecrypt)(UINT8* pBuf, UINT32 nLen);

typedef struct {
  TslSystemDataEncrypt slSystemDataEncrypt;
  TslSystemDataDecrypt slSystemDataDecrypt;
} TSHSLSystemDataCryptoRec;

typedef struct {
  UINT32 nVersion;
  TSHSLUserLoginRec UserLoginIntf;
  TSHSLUserLogoutRec UserLogoutIntf;
  TSHSLSystemDataCryptoRec SystemDataCryptoIntf;
} TSHSecurityLayerRec;
typedef TSHSecurityLayerRec* PSHSecurityLayerRec;

/* Virtual File System */
typedef UINT64 (*TVFSGetFileSize)(UINT m_Tag);
typedef UINT32 (*TVFSReadFileByOffset)(UINT m_Tag, UINT8* Buffer, UINT32 nLength, UINT64 nOffset);

typedef struct {
  UINT32 m_Flag;
  UINT m_Tag;
  TVFSGetFileSize m_GetFileSize;
  TVFSReadFileByOffset m_ReadFileByOffset;
} TFSFile_VFS;
typedef TFSFile_VFS* PFSFile_VFS;

/* Success codes */
#define S_OK    0x00000000
#define S_FALSE 0x00000001

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

/* Invalid data flags */
#if (FS_VERSION == FS_VERSION_16)
  #define INVALID_DATA_FLAG ((WORD)-1)
#elif (FS_VERSION == FS_VERSION_32)
  #define INVALID_DATA_FLAG ((DWORD)-1)
#elif (FS_VERSION == FS_VERSION_64)
  #define INVALID_DATA_FLAG ((UINT64)-1)
#endif

#define HFILE_ERROR INVALID_DATA_FLAG
#define INVALID_HANDLE_VALUE INVALID_DATA_FLAG

/* File access flags */
#define GENERIC_READ            0x80000000
#define GENERIC_WRITE           0x40000000
#define GENERIC_EXECUTE         0x20000000
#define GENERIC_ALL             0x10000000

/* Share mode flags */
#define FILE_SHARE_READ         0x00000001
#define FILE_SHARE_WRITE        0x00000002
#define FILE_SHARE_DELETE       0x00000004

/* File attributes */
#define FILE_ATTRIBUTE_READONLY     0x00000001
#define FILE_ATTRIBUTE_HIDDEN       0x00000002
#define FILE_ATTRIBUTE_SYSTEM       0x00000004
#define FILE_ATTRIBUTE_DIRECTORY    0x00000010
#define FILE_ATTRIBUTE_ARCHIVE      0x00000020
#define FILE_ATTRIBUTE_NORMAL       0x00000080
#define FILE_ATTRIBUTE_OFFLINE      0x00001000
#define FILE_FLAG_DELETE_ON_CLOSE   0x04000000
#define FILE_ATTRIBUTE_DELETE_ON_CLOSE FILE_FLAG_DELETE_ON_CLOSE
#define FILE_ATTRIBUTE_DELETED      0x80000000
#define INVALID_FILE_ATTRIBUTES    0xFFFFFFFF
#define FILE_FLAG_BACKUP_SEMANTICS  0x2000000

/* Creation disposition */
#define CREATE_NEW           1
#define CREATE_ALWAYS        2
#define OPEN_EXISTING        3
#define OPEN_ALWAYS          4
#define TRUNCATE_EXISTING    5

/* Move method */
#define FILE_BEGIN    0
#define FILE_CURRENT   1
#define FILE_END      2

/* Library names */
#ifdef _WIN32
  #define FSSHELL_NAME "FSShell.dll"
  #define FSKERNEL_NAME "FSKernel.dll"
#elif defined(__APPLE__) || defined(__MACH__)
  #define FSSHELL_NAME "libFSShell.dylib"
  #define FSKERNEL_NAME "libFSKernel.dylib"
#else
  #define FSSHELL_NAME "libFSShell.so"
  #define FSKERNEL_NAME "libFSKernel.so"
#endif

/* Error codes */
#define ERROR_SUCCESS 0
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_NO_MORE_FILES 18

/* Driver modes */
#define DRIVER_USB 0
#define DRIVER_USB_SCSI 1
#define DRIVER_USB_WINUSB 2

/* These functions should be provided by libfsshellc.so */
extern BOOL SHSetKernelFile(const char* sKernel);
extern TFSHandle SHInit(void);
extern BOOL SHFinal(TFSHandle SHHandle);
extern DWORD SHGetLastError(TFSHandle SHHandle);

#define SPEED_ERROR_DEVICE      -1
#define SPEED_ERROR_BADHUB      0 // HUB PORT not supports USB2.0
#define SPEED_ERROR_BADDEVICE   1 // USB Device not supports USB2.0
#define SPEED_USB2_0            2 // Both USB Device and HUB PORT support USB2.0

extern DWORD SHGetDriveSpeed(TFSHandle SHHandle, const char* szDriveName);
extern BOOL SHGetDriveList(TFSHandle SHHandle, char* sDriveList);
extern BOOL SHGetDriveListEx(TFSHandle SHHandle, char* sDriveList, DWORD nBaseSectorOffset);
extern BOOL SHSetDriveList(TFSHandle SHHandle, const char* sDriveNameList);
extern BOOL SHSetDriveSpeedDetect(TFSHandle SHHandle, BOOL bEnable);
extern BOOL SHSetReadSpeed(TFSHandle SHHandle, DWORD nPerBytes, DWORD nWaitMSC);
extern BOOL SHSetWriteSpeed(TFSHandle SHHandle, DWORD nPerBytes, DWORD nWaitMSC);
extern DWORD SHGetMaxTransSize(TFSHandle SHHandle);
extern BOOL SHSetMaxTransSize(TFSHandle SHHandle, DWORD nBytes);
extern DWORD SHGetParameter(TFSHandle SHHandle, const char* szParameter, DWORD nLength);
extern BOOL SHSetParameter(TFSHandle SHHandle, const char* szParameter);
extern BOOL SHGetDriveDeviceConnectionAddress(TFSHandle SHHandle, const char* szDriveName, DWORD* nBusNum, DWORD* nDevAddr);

extern DWORD SHGetSectorLenCommonArea(TFSHandle SHHandle);
extern DWORD SHGetSectorCountCommonArea(TFSHandle SHHandle);
extern BOOL SHReadSectorsCommonArea(TFSHandle SHHandle, DWORD nBeginLBA, DWORD nLength, UINT8* Buf);
extern BOOL SHWriteSectorsCommonArea(TFSHandle SHHandle, DWORD nBeginLBA, DWORD nLength, const UINT8* Buf);

extern BOOL SHSetSecurityLayer(TFSHandle SHHandle, PSHSecurityLayerRec SecurityLayerRec);

extern BOOL SHLoadDrive(TFSHandle SHHandle, char cDrive);
extern BOOL SHLoadDriveEx(TFSHandle SHHandle, char cDrive, UINT nBaseSectorOffset);
extern BOOL SHUnLoadDrive(TFSHandle SHHandle);
extern BOOL SHLoadFS(TFSHandle SHHandle);
extern BOOL SHLoadFSEx(TFSHandle SHHandle, BOOL bAutoFix);
extern BOOL SHUnLoadFS(TFSHandle SHHandle);

extern BOOL SHOpenAsUser(TFSHandle SHHandle, char cDrive, const char* sUser, const char* sPwd);
extern BOOL SHOpenAsUserEx(TFSHandle SHHandle, char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset);
extern BOOL SHOpenAsUserEx2(TFSHandle SHHandle, char cDrive, const char* sUser, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix);
extern BOOL SHOpen(TFSHandle SHHandle, char cDrive, const char* sPwd);
extern BOOL SHOpenEx(TFSHandle SHHandle, char cDrive, const char* sPwd, UINT nBaseSectorOffset);
extern BOOL SHOpenEx2(TFSHandle SHHandle, char cDrive, const char* sPwd, UINT nBaseSectorOffset, BOOL bAutoFix);
extern BOOL SHClose(TFSHandle SHHandle);
extern BOOL SHFlushBuffers(TFSHandle SHHandle);
extern BOOL SHChangePwd(TFSHandle SHHandle, const char* sNewPwd);
extern BOOL SHGetMountedIDList(TFSHandle SHHandle, char* sIDList);
extern BOOL SHFormat(TFSHandle SHHandle, const char* sID, BOOL bQuick);
extern BOOL SHFormatEx(TFSHandle SHHandle, const char* sID, BOOL bQuick, BOOL bSupportCheck);
extern BOOL SHGetDeviceSerialNumber(TFSHandle SHHandle, char* sDeviceSerialNumber);
extern BOOL SHUpdateCDROM(TFSHandle SHHandle, const char* sISOFile, void* pCallBack, UINT nCustomData);
extern BOOL SHUpdateCDROMWithFileHandle(TFSHandle SHHandle, TFSHandle hISOFile, void* pCallBack, UINT nCustomData);
extern BOOL SHUpdateCDROMWithFileVFS(TFSHandle SHHandle, PFSFile_VFS vISOFileVFS, void* pCallBack, UINT nCustomData);
extern BOOL SHUpdateCDROM2(TFSHandle SHHandle, const UINT8* pISOFileData, UINT nLen, void* pCallBack, UINT nCustomData);
extern UINT32 SHGetDeviceTotalSize(TFSHandle SHHandle, INT32* pSizeHigh);
extern BOOL SHGetDeviceLUNInfoList(TFSHandle SHHandle, TFSLUNInfoList* aLUNInfoList);
extern BOOL SHSetDeviceLUNReadOnly(TFSHandle SHHandle, const TFSLUNReadOnlyInfoList* aLUNReadOnlyInfoList, BOOL bTemp);
extern BOOL SHFormatEx2(TFSHandle SHHandle, const char* sID, UINT nSectorNumOfCluster, UINT nSectorNumOfClusterAttrMetaFlows, BOOL bQuick, BOOL bSupportCheck);
extern BOOL SHGetUserList(TFSHandle SHHandle, char* szUserList, DWORD* dwValueLen);
extern BOOL SHGetUserName(TFSHandle SHHandle, char* szUserName, DWORD* dwValueLen);
extern BOOL SHLogonUser(TFSHandle SHHandle, const char* sUser, const char* sPwd);
extern BOOL SHLogoutUser(TFSHandle SHHandle);
extern BOOL SHIsSystemUser(TFSHandle SHHandle, const char* sUser);
extern BOOL SHIsAdministrator(TFSHandle SHHandle, const char* sUser);
extern BOOL SHCreateUser(TFSHandle SHHandle, const char* sUser, const char* sPwd);
extern BOOL SHDeleteUser(TFSHandle SHHandle, const char* sUser);
extern BOOL SHGetUserProperty(TFSHandle SHHandle, const char* sUser, const char* sPropertyName, char* sPropertyValue, DWORD* dwValueLen);
extern BOOL SHSetUserProperty(TFSHandle SHHandle, const char* sUser, const char* sProperty);
extern BOOL SHGetUserPolicy(TFSHandle SHHandle, const char* sUser, const char* sPolicyName, char* sPolicyValue, DWORD* dwValueLen);
extern BOOL SHSetUserPolicy(TFSHandle SHHandle, const char* sUser, const char* sPolicy);
extern TFSHandle SHFindFirstFile(TFSHandle SHHandle, PTChar lpFileName, TFSFindData* lpFindFileData);
extern TFSHandle SHFindFirstFile2(TFSHandle SHHandle, PTChar lpFileName, UINT32 uTargetAttr, TFSFindData* lpFindFileData);
extern BOOL SHFindNextFile(TFSHandle SHHandle, TFSFileHandle hFindFile, TFSFindData* lpFindFileData);
extern BOOL SHFindClose(TFSHandle SHHandle, TFSFileHandle hFindFile);

extern BOOL SHGetDiskFreeSpace(TFSHandle SHHandle, PTChar lpRootPathName, DWORD* lpSectorsPerCluster, DWORD* lpBytesPerSector, DWORD* lpNumberOfFreeClusters, DWORD* lpTotalNumberOfClusters);
extern BOOL SHGetDiskFreeSpaceEx(TFSHandle SHHandle, PTChar lpDirectoryName, TLargeInteger* lpFreeBytesAvailableToCaller, TLargeInteger* lpTotalNumberOfBytes, TLargeInteger* lpTotalNumberOfFreeBytes);

extern TFSFileHandle SHCreateFile(TFSHandle SHHandle, PTChar lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, PFSSecurityAttributes lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, TFSFileHandle hTemplateFile);
extern BOOL SHDeleteFile(TFSHandle SHHandle, PTChar lpFileName);
extern BOOL SHMoveFile(TFSHandle SHHandle, PTChar lpExistingFileName, PTChar lpNewFileName);
extern BOOL SHWriteFile(TFSHandle SHHandle, TFSFileHandle hFile, const void* Buffer, DWORD nNumberOfBytesToWrite, DWORD* lpNumberOfBytesWritten, PFSOverlapped lpOverlapped);
extern BOOL SHReadFile(TFSHandle SHHandle, TFSFileHandle hFile, void* Buffer, DWORD nNumberOfBytesToRead, DWORD* lpNumberOfBytesRead, PFSOverlapped lpOverlapped);
extern BOOL SHFlushFileBuffers(TFSHandle SHHandle, TFSFileHandle hFile);
extern DWORD SHGetFileAttributes(TFSHandle SHHandle, PTChar lpFileName);
extern BOOL SHSetFileAttributes(TFSHandle SHHandle, PTChar lpFileName, DWORD dwFileAttributes);
extern BOOL SHSetFileAttributesByHandle(TFSHandle SHHandle, TFSHandle hFile, DWORD dwFileAttributes);
extern BOOL SHGetFileInformationByHandle(TFSHandle SHHandle, TFSHandle hFile, TFSByHandleFileInformation* lpFileInformation);
extern DWORD SHGetFileSize(TFSHandle SHHandle, TFSFileHandle hFile, void* lpFileSizeHigh);
extern BOOL SHGetFileTime(TFSHandle SHHandle, TFSFileHandle hFile, PFSFileTime lpCreationTime, PFSFileTime lpLastAccessTime, PFSFileTime lpLastWriteTime);
extern BOOL SHSetFileTime(TFSHandle SHHandle, TFSFileHandle hFile, const PFSFileTime lpCreationTime, const PFSFileTime lpLastAccessTime, const PFSFileTime lpLastWriteTime);
extern BOOL SHSetEndOfFile(TFSHandle SHHandle, TFSFileHandle hFile);
extern DWORD SHSetFilePointer(TFSHandle SHHandle, TFSFileHandle hFile, LongInt lDistanceToMove, void* lpDistanceToMoveHigh, DWORD dwMoveMethod);
extern BOOL SHCloseHandle(TFSHandle SHHandle, TFSHandle hObject);

extern BOOL SHCreateDirectory(TFSHandle SHHandle, PTChar lpPathName, PFSSecurityAttributes lpSecurityAttributes);
extern BOOL SHRemoveDirectory(TFSHandle SHHandle, PTChar lpPathName);

const char* GetModuleName(void);
BOOL IsDirectoryAttribute(UINT32 iAttribute);
BOOL IsFileAttribute(UINT32 iAttribute);

#ifndef _WIN32
long FSFileTimeToFileDate(const TFSFileTime* lpFileTime);
TFSFileTime FileDateToFSFileTime(long nFileDate);
#endif

#ifdef _WIN32
TFSFileTime WinFileTimeToFSFileTime(const FILETIME* lpFileTime);
FILETIME FSFileTimeToWinFileTime(const TFSFileTime* lpFileTime);
#endif

/* High-level file operations */
BOOL SHXFileExists(TFSHandle SHHandle, const char* sFile);
BOOL SHXDirectoryExists(TFSHandle SHHandle, const char* Dir);
BOOL SHXForceDirectories(TFSHandle SHHandle, const char* Dir);
BOOL SHXCreateDir(TFSHandle SHHandle, const char* Dir);
TFSHandle SHXFileCreate(TFSHandle SHHandle, const char* FileName, int Rights);
TFSHandle SHXFileOpen(TFSHandle SHHandle, const char* FileName, unsigned long Mode);
TFSHandle SHXFileOpenW(TFSHandle SHHandle, const wchar_t* FileName, unsigned long Mode);
TFSHandle SHXFileLoad(TFSHandle SHHandle, const char* FileName, unsigned long Mode);
int SHXFileRead(TFSHandle SHHandle, TFSHandle Handle, void* Buffer, unsigned long Count);
int SHXFileWrite(TFSHandle SHHandle, TFSHandle Handle, const void* Buffer, unsigned long Count);
long SHXFileSeek(TFSHandle SHHandle, TFSHandle Handle, long Offset, int Origin);
long long SHXFileSeek64(TFSHandle SHHandle, TFSHandle Handle, long long Offset, int Origin);
long long SHXFileSize64(TFSHandle SHHandle, TFSHandle Handle);
long long SHXFileSizeFromPath(TFSHandle SHHandle, TFSHandle Handle, const char* sFile);
int SHXFileGetAttrW(TFSHandle SHHandle, const wchar_t* FileName);
BOOL SHXFileClose(TFSHandle SHHandle, TFSHandle Handle);
TFSHandle SHXDirOpen(TFSHandle SHHandle, const char* DirName);
BOOL SHXSetDriverMode(TFSHandle SHHandle, int32_t nDriverMode);

#ifdef __cplusplus
}
#endif

#endif /* FS_SHELL_LIB_H */
