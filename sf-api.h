#ifndef SF_API_H
#define SF_API_H

#include <stdint.h>
#include <sys/types.h>

#include "fsshellc_lib.h"

// Driver mode constants
#define DRIVER_USB_SCSI 1

// Function pointer types matching the exported functions
typedef int (*SFDiskSetDriverModeFunc)(int nDriverMode);
typedef int (*SFDiskGetCountFunc)();
typedef int (*SFDiskOpenFunc)(const char * szDrive, const char * szPwd);
typedef int (*SFDiskCloseFunc)();
typedef int (*SFDiskSetPasswordFunc)(const char * szNewPwd);
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef unsigned int (*SFGetAttrExFunc)(const char * szFileName);
typedef int (*SFFormatFunc)(const char * szRootDir);
typedef int (*SFDiskUpdateCDROMFunc)(const char * szDrive, const char * szISOFile, void * pCallBack, size_t pCustomData);
typedef int (*SFDeleteFunc)(const char * szFileName);
typedef int (*SFRenameFunc)(const char * szOldName, const char * szNewName);
typedef int (*SFDiskGetDrivesFunc)(char * szDrives, int nBufferLength);

// External function declarations for the actual exported functions
extern int SFDiskSetDriverMode(int nDriverMode);
extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskOpenAsUser(const char * szDrive, const char * szUser, const char * szPwd);
extern int SFDiskClose();
extern int SFDiskSetPassword(const char * szNewPwd);
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern unsigned int SFGetAttrEx(const char * szFileName);
extern int SFFormat(const char * szRootDir);
extern int SFDiskUpdateCDROM(const char * szDrive, const char * szISOFile, void * pCallBack, size_t pCustomData);
extern int SFDiskUpdateCDROMWithFileHandle(const char * szDrive, size_t hISOFile, void * pCallBack, size_t pCustomData);
extern int SFDelete(const char * szFileName);
extern int SFRename(const char * szOldName, const char * szNewName);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#endif // SF_API_H