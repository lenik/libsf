/*****************************************************************************
 * fsshelllib.c: FSShellLib C implementation
 * Converted from fsshelllib.pas
 *****************************************************************************/

#include "fsshell.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include <dlfcn.h>
#endif

BOOL IsDirectoryAttribute(UINT32 iAttribute)
{
  return (iAttribute != INVALID_FILE_ATTRIBUTES) &&
         ((iAttribute & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY);
}

BOOL IsFileAttribute(UINT32 iAttribute)
{
  return (iAttribute != INVALID_FILE_ATTRIBUTES) &&
         ((iAttribute & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

/* File time conversion functions */
#ifndef _WIN32
long FSFileTimeToFileDate(const TFSFileTime* lpFileTime)
{
  struct tm tm_time;
  memset(&tm_time, 0, sizeof(tm_time));
  tm_time.tm_year = lpFileTime->wYear - 1900;
  tm_time.tm_mon = lpFileTime->wMonth - 1;
  tm_time.tm_mday = lpFileTime->wDay;
  tm_time.tm_hour = lpFileTime->wHour;
  tm_time.tm_min = lpFileTime->wMinute;
  tm_time.tm_sec = lpFileTime->wSecond;
  
  time_t t = mktime(&tm_time);
  return (long)t;
}

TFSFileTime FileDateToFSFileTime(long nFileDate)
{
  TFSFileTime result;
  memset(&result, 0, sizeof(result));
  
  time_t t = (time_t)nFileDate;
  struct tm* tm_time = localtime(&t);
  if (tm_time) {
    result.wYear = tm_time->tm_year + 1900;
    result.wMonth = tm_time->tm_mon + 1;
    result.wDay = tm_time->tm_mday;
    result.wHour = tm_time->tm_hour;
    result.wMinute = tm_time->tm_min;
    result.wSecond = tm_time->tm_sec;
  }
  
  return result;
}
#endif

#ifdef _WIN32
TFSFileTime WinFileTimeToFSFileTime(const FILETIME* lpFileTime)
{
  TFSFileTime result;
  SYSTEMTIME st;
  FILETIME localTime;
  
  FileTimeToLocalFileTime(lpFileTime, &localTime);
  FileTimeToSystemTime(&localTime, &st);
  
  result.wYear = st.wYear;
  result.wMonth = st.wMonth;
  result.wDayOfWeek = st.wDayOfWeek;
  result.wDay = st.wDay;
  result.wHour = st.wHour;
  result.wMinute = st.wMinute;
  result.wSecond = st.wSecond;
  result.wMilliseconds = st.wMilliseconds;
  
  return result;
}

FILETIME FSFileTimeToWinFileTime(const TFSFileTime* lpFileTime)
{
  FILETIME result;
  SYSTEMTIME st;
  FILETIME localTime;
  
  st.wYear = lpFileTime->wYear;
  st.wMonth = lpFileTime->wMonth;
  st.wDayOfWeek = lpFileTime->wDayOfWeek;
  st.wDay = lpFileTime->wDay;
  st.wHour = lpFileTime->wHour;
  st.wMinute = lpFileTime->wMinute;
  st.wSecond = lpFileTime->wSecond;
  st.wMilliseconds = lpFileTime->wMilliseconds;
  
  SystemTimeToFileTime(&st, &localTime);
  LocalFileTimeToFileTime(&localTime, &result);
  
  return result;
}
#endif

/* High-level file operations */
BOOL SHXFileExists(TFSHandle SHHandle, const char* sFile)
{
  DWORD dwFileAttributes;
  
  dwFileAttributes = SHGetFileAttributes(SHHandle, (PTChar)sFile);
  return IsFileAttribute(dwFileAttributes);
}

BOOL SHXDirectoryExists(TFSHandle SHHandle, const char* Dir)
{
  DWORD dwFileAttributes;
  
  dwFileAttributes = SHGetFileAttributes(SHHandle, (PTChar)Dir);
  return IsDirectoryAttribute(dwFileAttributes);
}

BOOL SHXCreateDir(TFSHandle SHHandle, const char* Dir)
{
  TFSHandle hDir;
  TFSFileTime lpCreationTimeFS, lpLastAccessTimeFS, lpLastWriteTimeFS;
  time_t now;
  struct tm* tm_now;
  
  if (!SHCreateDirectory(SHHandle, (PTChar)Dir, NULL)) {
    return FALSE;
  }
  
  hDir = SHXDirOpen(SHHandle, Dir);
  if (hDir != INVALID_HANDLE_VALUE) {
    time(&now);
    tm_now = localtime(&now);
    if (tm_now) {
      lpCreationTimeFS.wYear = tm_now->tm_year + 1900;
      lpCreationTimeFS.wMonth = tm_now->tm_mon + 1;
      lpCreationTimeFS.wDay = tm_now->tm_mday;
      lpCreationTimeFS.wHour = tm_now->tm_hour;
      lpCreationTimeFS.wMinute = tm_now->tm_min;
      lpCreationTimeFS.wSecond = tm_now->tm_sec;
      lpCreationTimeFS.wMilliseconds = 0;
      
      lpLastAccessTimeFS = lpCreationTimeFS;
      lpLastWriteTimeFS = lpCreationTimeFS;
      
      SHSetFileTime(SHHandle, hDir, &lpCreationTimeFS, &lpLastAccessTimeFS, &lpLastWriteTimeFS);
    }
    SHCloseHandle(SHHandle, hDir);
  }
  
  return TRUE;
}

BOOL SHXForceDirectories(TFSHandle SHHandle, const char* Dir)
{
  char* pathCopy;
  char* p;
  size_t len;
  
  if (!Dir || strlen(Dir) == 0) return FALSE;
  
  len = strlen(Dir);
  pathCopy = (char*)malloc(len + 1);
  if (!pathCopy) return FALSE;
  
  strcpy(pathCopy, Dir);
  
  /* Remove trailing path delimiter */
  while (len > 0 && (pathCopy[len-1] == '/' || pathCopy[len-1] == '\\')) {
    pathCopy[--len] = '\0';
  }
  
  if (len < 3 || SHXDirectoryExists(SHHandle, pathCopy)) {
    free(pathCopy);
    return TRUE;
  }
  
  /* Create parent directories recursively */
  p = pathCopy + len - 1;
  while (p > pathCopy && *p != '/' && *p != '\\') {
    p--;
  }
  
  if (p > pathCopy) {
    *p = '\0';
    if (!SHXForceDirectories(SHHandle, pathCopy)) {
      free(pathCopy);
      return FALSE;
    }
    *p = PATH_DELIM;
  }
  
  BOOL result = SHXCreateDir(SHHandle, pathCopy);
  free(pathCopy);
  return result;
}

TFSHandle SHXFileCreate(TFSHandle SHHandle, const char* FileName, int Rights)
{
  return SHCreateFile(SHHandle, (PTChar)FileName, 
                      GENERIC_READ | GENERIC_WRITE,
                      0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

TFSHandle SHXFileOpen(TFSHandle SHHandle, const char* FileName, unsigned long Mode)
{
  return SHXFileOpenW(SHHandle, (const wchar_t*)FileName, Mode);
}

TFSHandle SHXFileOpenW(TFSHandle SHHandle, const wchar_t* FileName, unsigned long Mode)
{
  DWORD dwDesiredAccess = 0;
  DWORD dwShareMode = 0;
  
  /* Map mode to access flags */
  switch (Mode & 3) {
    case 0: dwDesiredAccess = GENERIC_READ; break;
    case 1: dwDesiredAccess = GENERIC_WRITE; break;
    case 2: dwDesiredAccess = GENERIC_READ | GENERIC_WRITE; break;
    default: return INVALID_HANDLE_VALUE;
  }
  
  /* Map share mode */
  switch ((Mode & 0xF0) >> 4) {
    case 0: case 1: dwShareMode = 0; break;
    case 2: dwShareMode = FILE_SHARE_READ; break;
    case 3: dwShareMode = FILE_SHARE_WRITE; break;
    case 4: dwShareMode = FILE_SHARE_READ | FILE_SHARE_WRITE; break;
    default: return INVALID_HANDLE_VALUE;
  }
  
  return SHCreateFile(SHHandle, (PTChar)FileName, dwDesiredAccess,
                      dwShareMode, NULL, OPEN_EXISTING,
                      FILE_ATTRIBUTE_NORMAL, 0);
}

TFSHandle SHXFileLoad(TFSHandle SHHandle, const char* FileName, unsigned long Mode)
{
  DWORD dwDesiredAccess = 0;
  DWORD dwShareMode = 0;
  
  switch (Mode & 3) {
    case 0: dwDesiredAccess = GENERIC_READ; break;
    case 1: dwDesiredAccess = GENERIC_WRITE; break;
    case 2: dwDesiredAccess = GENERIC_READ | GENERIC_WRITE; break;
    default: return INVALID_HANDLE_VALUE;
  }
  
  switch ((Mode & 0xF0) >> 4) {
    case 0: case 1: dwShareMode = 0; break;
    case 2: dwShareMode = FILE_SHARE_READ; break;
    case 3: dwShareMode = FILE_SHARE_WRITE; break;
    case 4: dwShareMode = FILE_SHARE_READ | FILE_SHARE_WRITE; break;
    default: return INVALID_HANDLE_VALUE;
  }
  
  return SHCreateFile(SHHandle, (PTChar)FileName, dwDesiredAccess,
                      dwShareMode, NULL, OPEN_ALWAYS,
                      FILE_ATTRIBUTE_NORMAL, 0);
}

int SHXFileRead(TFSHandle SHHandle, TFSHandle Handle, void* Buffer, unsigned long Count)
{
  DWORD dwBytesRead = 0;
  
  if (!SHReadFile(SHHandle, Handle, Buffer, Count, &dwBytesRead, NULL)) {
    return -1;
  }
  
  return (int)dwBytesRead;
}

int SHXFileWrite(TFSHandle SHHandle, TFSHandle Handle, const void* Buffer, unsigned long Count)
{
  DWORD dwBytesWritten = 0;
  
  if (!SHWriteFile(SHHandle, Handle, Buffer, Count, &dwBytesWritten, NULL)) {
    return -1;
  }
  
  return (int)dwBytesWritten;
}

long SHXFileSeek(TFSHandle SHHandle, TFSHandle Handle, long Offset, int Origin)
{
  return (long)SHSetFilePointer(SHHandle, Handle, Offset, NULL, Origin);
}

long long SHXFileSeek64(TFSHandle SHHandle, TFSHandle Handle, long long Offset, int Origin)
{
  DWORD dwSizeHigh;
  DWORD dwSizeLow;
  long long result;
  
  dwSizeHigh = (DWORD)(Offset >> 32);
  dwSizeLow = (DWORD)(Offset & 0xFFFFFFFF);
  
  result = Offset;
  dwSizeLow = SHSetFilePointer(SHHandle, Handle, (LongInt)dwSizeLow, &dwSizeHigh, Origin);
  
  if (dwSizeLow == 0xFFFFFFFF && SHGetLastError(SHHandle) != 0) {
    dwSizeHigh = 0xFFFFFFFF;
  }
  
  result = ((long long)dwSizeHigh << 32) | dwSizeLow;
  return result;
}

long long SHXFileSize64(TFSHandle SHHandle, TFSHandle Handle)
{
  DWORD dwSizeL, dwSizeH = 0;
  
  dwSizeL = SHGetFileSize(SHHandle, Handle, &dwSizeH);
  return ((long long)dwSizeH << 32) | dwSizeL;
}

long long SHXFileSizeFromPath64(TFSHandle SHHandle, TFSHandle Handle, const char* sFile)
{
  TFSHandle FindHandle;
  TFSFindData FindFileData;
  long long result = 0;
  
  FindHandle = SHFindFirstFile(SHHandle, (PTChar)sFile, &FindFileData);
  if (FindHandle == INVALID_HANDLE_VALUE) return 0;
  
  result = ((long long)FindFileData.nFileSizeHigh << 32) | FindFileData.nFileSizeLow;
  SHFindClose(SHHandle, FindHandle);
  
  return result;
}

int SHXFileGetAttrW(TFSHandle SHHandle, const wchar_t* FileName)
{
  return (int)SHGetFileAttributes(SHHandle, (PTChar)FileName);
}

BOOL SHXFileClose(TFSHandle SHHandle, TFSHandle Handle)
{
  return SHCloseHandle(SHHandle, Handle);
}

TFSHandle SHXDirOpen(TFSHandle SHHandle, const char* DirName)
{
  return SHCreateFile(SHHandle, (PTChar)DirName,
                      GENERIC_READ | GENERIC_WRITE,
                      FILE_SHARE_READ | FILE_SHARE_WRITE,
                      NULL, OPEN_EXISTING,
                      FILE_FLAG_BACKUP_SEMANTICS, 0);
}

BOOL SHXSetDriverMode(TFSHandle SHHandle, int32_t nDriverMode)
{
  char param[256];
  
  snprintf(param, sizeof(param), "disk=set_driver_mode=%d;", nDriverMode);
  return SHSetParameter(SHHandle, param);
}