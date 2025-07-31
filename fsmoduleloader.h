#ifndef FS_MODULE_LOADER_H
#define FS_MODULE_LOADER_H

#include <stdio.h>
#include <stdlib.h>

#if defined (__ANDROID__) 
#include <sys/types.h>
#include <dirent.h>
#include <assert.h>
#include <errno.h>
#include <string.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#if defined( __linux ) 
#include <stdint.h>
#endif

#if defined( _WIN32 )
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern HMODULE hDLL;

#ifdef __cplusplus
}
#endif

#else //Linux MAC ...

#ifdef __cplusplus
extern "C" {
#endif

struct dl_info_t
{
    char * dli_fname;
    void * dli_fbase;
    char * dli_sname;
    void * dli_saddr;
};

typedef size_t HMODULE;

extern char* GetModuleFileName();
extern size_t GetModuleHandle(const char* ModuleName);
extern size_t GetModuleHandleA(const char* ModuleName);
extern size_t LoadLibraryA(const char* ModuleName);
extern void FreeLibrary(HMODULE hLib);
extern void* GetProcAddress(HMODULE hLib, const char * sFunc);

#ifdef __cplusplus
}
#endif

#endif


#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
extern wchar_t g_FSLibPath[]; //unicode
#else
extern char g_FSLibPath[]; //utf8
#endif

extern void * GetFuncAddress(const char* szLibName, const char* szFunc);
#if defined( _WIN32 ) 
extern void* GetFuncAddressW(const wchar_t* szLibNameW, const char* szFunc);
#endif

extern void FreeLib(const char* szLibName);
#if defined( _WIN32 ) 
extern void FreeLibW(const wchar_t* szLibNameW);
#endif

#ifdef __cplusplus
}
#endif

#endif
