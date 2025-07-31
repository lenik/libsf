#include <stdio.h>
#include <stdlib.h>
#include "fsshellc_lib.h"
#include "fsmoduleloader.h"


// MATLAB MEX compiler header
#if defined( MATLAB_MEX_FILE)
#ifndef __MATLAB__
#define __MATLAB__
#endif
#endif

#if defined(__MATLAB__)
#include "mex.h"
#endif


#if defined( __ANDROID__ )
#include <android/log.h>
#endif

// 调试日志开关
#if defined( __ANDROID__ )
  #undef ENABLE_DEBUG_LOGGING
  //#define ENABLE_DEBUG_LOGGING
#else
  #undef ENABLE_DEBUG_LOGGING
  //#define ENABLE_DEBUG_LOGGING
#endif

#ifdef ENABLE_DEBUG_LOGGING

  #if defined( __ANDROID__ )
    #define LogCat(prio, szTag ,  szText)   __android_log_write(prio, szTag, szText)
    #define LogDbg(szText)  LogCat(ANDROID_LOG_DEBUG, "FSShellC_Lib.c ", szText)

  #else

    #if defined( __linux )
    #define LINUX_LOG_DEBUG "linux_log_debug"
    #define LogCat(prio, szTag ,  szText)   printf("%s	%s	%s", prio, szTag, szText)
    #define LogDbg(szText)  LogCat(LINUX_LOG_DEBUG, "FSShellC_Lib.c ", szText)
    #endif


    #if defined( _WIN32 )
    static void LogCat(int prio, const char* szTag, const char* szText) 
    {
      char* szLog;
      int nLen = (int)strlen((const char *)szText)+(int)strlen((const char *)szTag);
      szLog = (char*)malloc(nLen+32);
      sprintf(szLog, "%s : %s \n", szTag, szText);
      #if defined(__MATLAB__)
      mexPrintf(szLog);
      #else      
      //printf(szLog);
      OutputDebugStringA(szLog);
      #endif
      free(szLog);
    }
    static void LogDbg(const char* szText) 
    {
      LogCat(1, "FSShellC_Lib.c", szText);
    }
    #endif
  
  #endif

#else

  #define LogCat(prio, szTag ,  szText) 
  #define LogDbg(szText)

#endif

#ifdef __MUSL__
PFSFInitMuslSystem pSFInitMuslSystem;
#endif

PFSFGetLastError pSFGetLastError;

PFSFDiskSetDriverMode pSFDiskSetDriverMode;
PFSFDiskGetCount pSFDiskGetCount;
PFSFDiskGetCountByID pSFDiskGetCountByID;

PFSFDiskSetUSBTransHelper pSFDiskSetUSBTransHelper;

PFSFDiskGetDrives pSFDiskGetDrives;
PFSFDiskGetConnectionAddress pSFDiskGetConnectionAddress;
PFSFDiskGetSN pSFDiskGetSN;
PFSFDiskGetCapacity pSFDiskGetCapacity;
PFSFDiskGetLUNInfoList pSFDiskGetLUNInfoList;
PFSFDiskSetLUNReadOnly pSFDiskSetLUNReadOnly;

PFSFDiskOpen pSFDiskOpen;
PFSFDiskOpenAsUser pSFDiskOpenAsUser;
PFSFDiskClose pSFDiskClose;
PFSFDiskSetPassword pSFDiskSetPassword;

PFSFDiskUpdateCDROM pSFDiskUpdateCDROM;
PFSFDiskUpdateCDROMWithFileHandle pSFDiskUpdateCDROMWithFileHandle;

PFSFCommonAreaReadBuffer pSFCommonAreaReadBuffer;
PFSFCommonAreaWriteBuffer pSFCommonAreaWriteBuffer;

PFSFGetCapacity pSFGetCapacity;
PFSFFormat pSFFormat;

PFSFNewDir pSFNewDir;
PFSFRemoveDir pSFRemoveDir;
PFSFCreate pSFCreate;
PFSFOpenReadOnly pSFOpenReadOnly;
PFSFOpen pSFOpen;
PFSFOpenW pSFOpenW;
PFSFOpenAsDir pSFOpenAsDir;
PFSFClose pSFClose;
PFSFDelete pSFDelete;
PFSFRename pSFRename;
PFSFGetAttr pSFGetAttr;
PFSFGetAttrEx pSFGetAttrEx;
PFSFSeek32 pSFSeek32;
PFSFSeek64 pSFSeek64;
PFSFSeek pSFSeek;
PFSFRead pSFRead;
PFSFWrite pSFWrite;
PFSFGetSize pSFGetSize;
PFSFSetSize pSFSetSize;
PFSFGetTime pSFGetTime;
PFSFSetTime pSFSetTime;
PFSFFindDirFile pSFFindDirFile;
PFSFSetFileListSeparators pSFSetFileListSeparators;
PFSFGetFileList pSFGetFileList;
PFSFGetFileListW pSFGetFileListW;

PFSFLogToTemp pSFLogToTemp;
PFSFSetLogFunc pSFSetLogFunc;

#ifdef _DO_NOT_HAVE_S
int sprintf_s(
   char *buffer,
   size_t sizeOfBuffer,
   const char *format ,...)
{
    va_list ap;

    va_start(ap, format);
    int res = vsprintf(buffer, format, ap);
    va_end(ap);
    return res;
}
#endif

char * SFGetVersion()
{
	return "1.0.0";
}

char * SFTest()
{
	char * szTmp;
	HMODULE hLib2=0;
	HMODULE hLib3=0;
	HMODULE hLib1 = (HMODULE)GetModuleHandleA(DLL_NAME);
	if (hLib1<(HMODULE)32)
	{
		hLib2 = (HMODULE)LoadLibraryA(DLL_NAME);
		hLib3 = (HMODULE)GetModuleHandleA(DLL_NAME);
	}

	szTmp= (char*)malloc(512);
	
#ifdef _MSC_VER
	#if _WIN64
    #if defined(__MATLAB__)
    mexPrintf(szTmp, "h1=%llu, h2=%llu, h3=%llu",  (unsigned long long)hLib1,  (unsigned long long)hLib2,  (unsigned long long)hLib3);
    #else
    sprintf_s(szTmp, 128, "h1=%llu, h2=%llu, h3=%llu",  (unsigned long long)hLib1, (unsigned long long)hLib2, (unsigned long long)hLib3);
    #endif		
	#else
    #if defined(__MATLAB__)
    mexPrintf(szTmp, "h1=%d, h2=%d, h3=%d",  hLib1, hLib2, hLib3);
    #else	
    sprintf_s(szTmp, 128, "h1=%d, h2=%d, h3=%d",  hLib1, hLib2, hLib3);
    #endif		
	#endif
#else
	#if defined(__i386__) ||defined(__arm__) 
	sprintf(szTmp, "h1=%d, h2=%d, h3=%d",  hLib1, hLib2, hLib3);
	#elif defined(__x86_64__)|| defined(__aarch64__)
	sprintf(szTmp, "h1=%lu, h2=%lu, h3=%lu",  hLib1, hLib2, hLib3);
	#endif
#endif 
	return szTmp;
}

int LogFunc (int nType, char* szTag, char * szText)
{
#if defined( __ANDROID__ )
	LogCat(nType, szTag ,  szText);
#endif
	return 0;
}

#ifdef __MUSL__
void SFInitMuslSystem()
{
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFInitMuslSystem)
	{
		pSFInitMuslSystem = (PFSFInitMuslSystem)GetFuncAddress(DLL_NAME, "_InitMuslSystem");
	}
	
	if (!pSFInitMuslSystem)
	{
	  printf("libFSShellC: SFInitMuslSystem not found..\r\n");
	}
	else
	{
	  //printf("SFInitMuslSystem..\r\n");
		pSFInitMuslSystem();
	}
	#endif
	return ;
}
#endif

uint32_t SFGetLastError()
{
	int iRet = (uint32_t)-1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetLastError)
	{
		pSFGetLastError = (PFSFGetLastError)GetFuncAddress(DLL_NAME, "SFGetLastError");
	}
	
	if (!pSFGetLastError)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetLastError not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetLastError not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
		printf("libFSShellC: SFGetLastError not Found \n");
      #endif
	  exit(1);
    #endif 
	}
	else
	{
		//SFSetLogFunc(&LogFunc);
		iRet = pSFGetLastError();
	}
	#endif
	return iRet;
}

int SFDiskSetDriverMode(int nDriverMode)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskSetDriverMode)
	{
		pSFDiskSetDriverMode = (PFSFDiskSetDriverMode)GetFuncAddress(DLL_NAME, "SFDiskSetDriverMode");
	}
	
	if (!pSFDiskSetDriverMode)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskSetDriverMode not Found \n");
    #else
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskSetDriverMode not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      
      #endif
	  exit(1);
	#endif
	}
	else
	{
		//SFSetLogFunc(&LogFunc);
		iRet = pSFDiskSetDriverMode((int32_t)nDriverMode);
	}
	#endif
	return iRet;
}

int SFDiskGetCount()
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetCount)
	{
		pSFDiskGetCount = (PFSFDiskGetCount)GetFuncAddress(DLL_NAME, "SFDiskGetCount");
	}
	
	if (!pSFDiskGetCount)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetCount not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetCount not Found", "libFSShellC", 0);
      
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
		printf("libFSShellC: SFDiskGetCount not Found \n");
      #endif
	  exit(1);
    #endif 
	}
	else
	{
		//SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetCount();
	}
	#endif
	return iRet;
}

int SFDiskGetCountByID(uint16_t wVID, uint16_t wPID)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetCountByID)
	{
		pSFDiskGetCountByID = (PFSFDiskGetCountByID)GetFuncAddress(DLL_NAME, "SFDiskGetCountByID");
	}
	
	if (!pSFDiskGetCountByID)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetCountByID not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetCountByID not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif
	}
	else
	{
		//SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetCountByID(wVID, wPID);
	}
	#endif
	return iRet;
}

int SFDiskSetUSBTransHelper(size_t helper_control_transfer, size_t helper_bulk_transfer)
{

	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskSetUSBTransHelper)
	{
		pSFDiskSetUSBTransHelper = (PFSFDiskSetUSBTransHelper)GetFuncAddress(DLL_NAME, "SFDiskSetUSBTransHelper");
	}
	
	if (!pSFDiskSetUSBTransHelper)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskSetUSBTransHelper not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskSetUSBTransHelper not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif
	}
	else
	{
		//SFSetLogFunc(&LogFunc);
		iRet = pSFDiskSetUSBTransHelper(helper_control_transfer, helper_bulk_transfer);
	}
	#endif
	return iRet;
}

int SFDiskGetDrives(char * szDrives, int nBufferLength)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetDrives)
	{
		pSFDiskGetDrives = (PFSFDiskGetDrives)GetFuncAddress(DLL_NAME, "SFDiskGetDrives");
	}
	
	if (!pSFDiskGetDrives)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetDrives not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetDrives not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetDrives(szDrives, nBufferLength);
	}
	#endif
	return iRet;	
}

int SFDiskGetConnectionAddress(const char * szDrive, uint32_t * nBusNum, uint32_t * nDevAddr)
{

	int iRet = 0;

	//printf("pSFDiskGetConnectionAddress=aaaaa \n");


	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetConnectionAddress)
	{
		//printf("pSFDiskGetConnectionAddress=sss0 \n");
		pSFDiskGetConnectionAddress = (PFSFDiskGetConnectionAddress)GetFuncAddress(DLL_NAME, "SFDiskGetConnectionAddress");
		//printf("pSFDiskGetConnectionAddress=www0 \n");
	}
	
	if (!pSFDiskGetConnectionAddress)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetConnectionAddress not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetConnectionAddress not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		//printf("pSFDiskGetConnectionAddress=0");
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetConnectionAddress(szDrive, nBusNum, nDevAddr);
		//printf("pSFDiskGetConnectionAddress=1");
	} 
	#endif

	return iRet;
}

int SFDiskGetSN(const char * szDrive, char * szSerial, int32_t nBufferLength)
{

	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetSN)
	{
		pSFDiskGetSN = (PFSFDiskGetSN)GetFuncAddress(DLL_NAME, "SFDiskGetSN");
	}
	
	if (!pSFDiskGetSN)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetSN not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetSN not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetSN(szDrive, szSerial, nBufferLength);
	}
	#endif
	return iRet;	
}

int SFDiskGetCapacity(const char * szDrive, int64_t * nSize)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetCapacity)
	{
		pSFDiskGetCapacity = (PFSFDiskGetCapacity)GetFuncAddress(DLL_NAME, "SFDiskGetCapacity");
	}
	
	if (!pSFDiskGetCapacity)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetCapacity not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetCapacity not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetCapacity(szDrive, nSize);
	}
	#endif
	return iRet;
}

int SFDiskGetLUNInfoList(const char * szDrive, struct TFSLUNInfoList * aLUNInfoList)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskGetLUNInfoList)
	{
		pSFDiskGetLUNInfoList = (PFSFDiskGetLUNInfoList)GetFuncAddress(DLL_NAME, "SFDiskGetLUNInfoList");
	}
	
	if (!pSFDiskGetLUNInfoList)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskGetLUNInfoList not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskGetLUNInfoList not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskGetLUNInfoList(szDrive, aLUNInfoList);
	}
	#endif
	return iRet;

}

int SFDiskSetLUNReadOnly(const char * szDrive, struct TFSLUNReadOnlyInfoList * aLUNReadOnlyInfoList, int32_t bTemp)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskSetLUNReadOnly)
	{
		pSFDiskSetLUNReadOnly = (PFSFDiskSetLUNReadOnly)GetFuncAddress(DLL_NAME, "SFDiskSetLUNReadOnly");
	}
	
	if (!pSFDiskSetLUNReadOnly)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskSetLUNReadOnly not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskSetLUNReadOnly not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskSetLUNReadOnly(szDrive, aLUNReadOnlyInfoList, bTemp);
	}
	#endif
	return iRet;

}


//sucess - 0
//fail   - <0
//szDrive in android: 001.041=413456(busnum.devadd=filehandle)
int SFDiskOpen(const char * szDrive, const char * szPwd )
{
	int iRet = -1;
	
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskOpen)
	{
		//printf("SFDiskOpen11... \n"); 
		#if defined( __linux )
		LogDbg("GetFuncAddress SFDiskOpen Begin\n");
		#endif
		pSFDiskOpen = (PFSFDiskOpen)GetFuncAddress(DLL_NAME, "SFDiskOpen");
		#if defined( __linux ) 
		LogDbg("GetFuncAddress SFDiskOpen End\n");
		#endif
	}
	
	if (!pSFDiskOpen)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskOpen not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskOpen not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #if defined( __linux ) 
      LogDbg("GetFuncAddress SFDiskOpen FAIL\n");
      #endif      
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		#if defined( __linux ) 
		LogDbg("SFDiskOpen 1\n");
		#endif
		SFSetLogFunc(&LogFunc);
		#if defined( __linux ) 
		LogDbg("SFDiskOpen 2\n");
		#endif
		iRet = pSFDiskOpen(szDrive, szPwd);
		#if defined( __linux ) 
		LogDbg("SFDiskOpen 3\n");
		#endif
	}
	#endif
	return iRet;	
}

int SFDiskOpenAsUser(const char * szDrive, const char * szUser, const char * szPwd )
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskOpenAsUser)
	{
		pSFDiskOpenAsUser = (PFSFDiskOpenAsUser)GetFuncAddress(DLL_NAME, "SFDiskOpenAsUser");
	}
	
	if (!pSFDiskOpenAsUser)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskOpenAsUser not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskOpenAsUser not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskOpenAsUser(szDrive, szUser, szPwd);
	}
	#endif
	return iRet;	
}

int SFDiskClose()
{
	int iRet = 0;
	LogDbg("SFDiskClose begin");
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskClose)
	{
		//LogDbg("SFDiskClose 01");
		//LogDbg("SFDiskClose "DLL_NAME);
		pSFDiskClose = (PFSFDiskClose)GetFuncAddress(DLL_NAME, "SFDiskClose");
		//LogDbg("SFDiskClose 02");
	}
	
	if (!pSFDiskClose)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskClose not Found \n");
    #else		
      #if defined( _WIN32 ) 
      MessageBoxA(0, "libFSShellC: SFDiskClose not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      LogDbg("SFDiskClose not Found");
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		//LogDbg("SFDiskClose 1");
		//iRet = 4;
		iRet = pSFDiskClose();
	}
	#endif
	//LogDbg("SFDiskClose end");
	return iRet;
}

int SFDiskSetPassword(const char * szNewPwd)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskSetPassword)
	{
		pSFDiskSetPassword = (PFSFDiskSetPassword)GetFuncAddress(DLL_NAME, "SFDiskSetPassword");
	}
	
	if (!pSFDiskSetPassword)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFDiskSetPassword not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFDiskSetPassword not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFDiskSetPassword(szNewPwd);
	}
	#endif
	return iRet;

}

int SFDiskUpdateCDROM(const char* szDrive, const char* szISOFile, void* pCallBack, size_t pCustomData)
{
	int iRet = 0;
#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskUpdateCDROM)
	{
		pSFDiskUpdateCDROM = (PFSFDiskUpdateCDROM)GetFuncAddress(DLL_NAME, "SFDiskUpdateCDROM");
	}

	if (!pSFDiskUpdateCDROM)
	{
#if defined(__MATLAB__)
		mexPrintf("libFSShellC: SFDiskUpdateCDROM not Found \n");
#else	
#if defined( _WIN32 )
		MessageBoxA(0, "libFSShellC: SFDiskUpdateCDROM not Found", "libFSShellC", 0);
#endif
#if defined( __ANDROID__ ) || defined( __linux ) 
#endif
		exit(1);
#endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskUpdateCDROM(szDrive, szISOFile, pCallBack, pCustomData);
	}
#endif
	return iRet;
}

int SFDiskUpdateCDROMWithFileHandle(const char* szDrive, size_t hISOFile, void* pCallBack, size_t pCustomData)
{
	int iRet = 0;
#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFDiskUpdateCDROMWithFileHandle)
	{
		pSFDiskUpdateCDROMWithFileHandle = (PFSFDiskUpdateCDROMWithFileHandle)GetFuncAddress(DLL_NAME, "SFDiskUpdateCDROM");
	}

	if (!pSFDiskUpdateCDROMWithFileHandle)
	{
#if defined(__MATLAB__)
		mexPrintf("libFSShellC: SFDiskUpdateCDROM not Found \n");
#else		
#if defined( _WIN32 )
		MessageBoxA(0, "libFSShellC: SFDiskUpdateCDROM not Found", "libFSShellC", 0);
#endif
#if defined( __ANDROID__ ) || defined( __linux ) 
#endif
		exit(1);
#endif  
	}
	else
	{
		SFSetLogFunc(&LogFunc);
		iRet = pSFDiskUpdateCDROMWithFileHandle(szDrive, hISOFile, pCallBack, pCustomData);
	}
#endif
	return iRet;
}

int SFCommonAreaReadBuffer(const char * szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFCommonAreaReadBuffer)
	{
		pSFCommonAreaReadBuffer = (PFSFCommonAreaReadBuffer)GetFuncAddress(DLL_NAME, "SFCommonAreaReadBuffer");
	}

	if (!pSFCommonAreaReadBuffer)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFCommonAreaReadBuffer not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFCommonAreaReadBuffer not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFCommonAreaReadBuffer(szDrive, nOffset, p_buffer, i_len, i_retlen);
	}
	#endif
	return iRet;
}

int SFCommonAreaWriteBuffer(const char * szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFCommonAreaWriteBuffer)
	{
		pSFCommonAreaWriteBuffer = (PFSFCommonAreaWriteBuffer)GetFuncAddress(DLL_NAME, "SFCommonAreaWriteBuffer");
	}

	if (!pSFCommonAreaWriteBuffer)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFCommonAreaWriteBuffer not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFCommonAreaWriteBuffer not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFCommonAreaWriteBuffer(szDrive, nOffset, p_buffer, i_len, i_retlen);
	}
	#endif
	return iRet;
}

int SFGetCapacity(const char * szRootDir, int64_t * nTotalSize, int64_t * nFreeSize)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetCapacity)
	{
		pSFGetCapacity = (PFSFGetCapacity)GetFuncAddress(DLL_NAME, "SFGetCapacity");
	}

	if (!pSFGetCapacity)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetCapacity not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetCapacity not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFGetCapacity(szRootDir, nTotalSize, nFreeSize);
	}
	#endif
	return iRet;
}

int SFFormat(const char * szRootDir)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFFormat)
	{
		pSFFormat = (PFSFFormat)GetFuncAddress(DLL_NAME, "SFFormat");
	}

	if (!pSFFormat)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFFormat not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFFormat not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFFormat(szRootDir);
	}
	#endif
	return iRet;
}

int SFNewDir(const char * szDir, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFNewDir)
	{
		pSFNewDir = (PFSFNewDir)GetFuncAddress(DLL_NAME, "SFNewDir");
	}

	if (!pSFNewDir)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFNewDir not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFNewDir not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFNewDir(szDir);
	}
	#endif
	return iRet;
}

int SFRemoveDir(const char * szDir, ...) {
		int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFRemoveDir)
		{
			pSFRemoveDir = (PFSFRemoveDir)GetFuncAddress(DLL_NAME, "SFRemoveDir");
		}

		if (!pSFRemoveDir)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFRemoveDir not Found \n");
      #else		
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFRemoveDir not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFRemoveDir(szDir);
		}
		#endif
		return iRet;
}

int SFCreate(const char * szFileName, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFCreate)
	{
		pSFCreate = (PFSFCreate)GetFuncAddress(DLL_NAME, "SFCreate");
	}

	if (!pSFCreate)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFCreate not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFCreate not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      LogDbg("libFSShellC: SFCreate not Found");
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFCreate(szFileName);
	}
	#endif
	return iRet;
}

int SFOpenReadOnly(const char * szFileName, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFOpenReadOnly)
	{
		pSFOpenReadOnly = (PFSFOpenReadOnly)GetFuncAddress(DLL_NAME, "SFOpenReadOnly");
	}

	if (!pSFOpenReadOnly)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFOpenReadOnly not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFOpenReadOnly not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFOpenReadOnly(szFileName);
	}
	#endif
	return iRet;
}

int SFOpen(const char * szFileName, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFOpen)
	{
		pSFOpen = (PFSFOpen)GetFuncAddress(DLL_NAME, "SFOpen");
	}
	
	if (!pSFOpen)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFOpen not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFOpen not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFOpen(szFileName);
	}
	#endif
	return iRet;
}

int SFOpenW(const uint16_t/*w_char*/ * szFileName, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux )
	if (!pSFOpenW)
	{
		pSFOpenW = (PFSFOpenW)GetFuncAddress(DLL_NAME, "SFOpenW");
	}

	if (!pSFOpenW)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFOpenW not Found \n");
    #else
		#if defined( _WIN32 )
		MessageBoxA(0, "libFSShellC: SFOpenW not Found", "libFSShellC", 0);
		//abort();
		#endif
		#if defined( __ANDROID__ ) || defined( __linux )
		#endif
		exit(1);
	#endif  
	}
	else
	{
		iRet = pSFOpenW(szFileName);
	}
	#endif
	return iRet;
}

int SFOpenAsDir(const char * szDirName, ...)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFOpenAsDir)
	{
		pSFOpenAsDir = (PFSFOpenAsDir)GetFuncAddress(DLL_NAME, "SFOpenAsDir");
	}
	
	if (!pSFOpenAsDir)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFOpenAsDir not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFOpenAsDir not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFOpenAsDir(szDirName);
	}
	#endif
	return iRet;

}

int SFClose(int fd)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFClose)
	{
		pSFClose = (PFSFClose)GetFuncAddress(DLL_NAME, "SFClose");
	}
	
	if (!pSFClose)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFClose not Found \n");
    #else		
      #if defined( _WIN32 ) 
      MessageBoxA(0, "libFSShellC: SFClose not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFClose(fd);
	}
	#endif
	return iRet;
}

int SFDelete(const char * szFileName)
{
		int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFDelete)
		{
			pSFDelete = (PFSFDelete)GetFuncAddress(DLL_NAME, "SFDelete");
		}

		if (!pSFDelete)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFDelete not Found \n");
      #else			
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFDelete not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFDelete(szFileName);
		}
		#endif
		return iRet;
}

int SFRename(const char * szOldName, const char * szNewName)
{
		int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFRename)
		{
			pSFRename = (PFSFRename)GetFuncAddress(DLL_NAME, "SFRename");
		}

		if (!pSFRename)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFRename not Found \n");
      #else		
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFRename not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFRename(szOldName, szNewName);
		}
		#endif
		return iRet;
}

uint32_t SFGetAttr(int fd)
{
	uint32_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetAttr)
	{
		pSFGetAttr = (PFSFGetAttr)GetFuncAddress(DLL_NAME, "SFGetAttr");
	}
	
	if (!pSFGetAttr)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetAttr not Found \n");
    #else			
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetAttr not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFGetAttr(fd);
	}
	#endif
	return iRet;
}

uint32_t SFGetAttrEx(const char * szFileName)
{
	uint32_t iRet = (uint32_t)-1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetAttrEx)
	{
		pSFGetAttrEx = (PFSFGetAttrEx)GetFuncAddress(DLL_NAME, "SFGetAttrEx");
	}
	
	if (!pSFGetAttrEx)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetAttrEx not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetAttrEx not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif	
	  exit(1);
    #endif	  
	}
	else
	{
		iRet = pSFGetAttrEx(szFileName);
	}
	#endif
	return iRet;
} 

uint32_t SFSeek32(int fd, int32_t i_pos, int32_t nMode)
{
	uint32_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	//FS_UNUSED(nMode);

	if (!pSFSeek32)
	{
		pSFSeek32 = (PFSFSeek32)GetFuncAddress(DLL_NAME, "SFSeek32");
	}

	if (!pSFSeek32)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFSeek32 not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFSeek32 not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFSeek32(fd, i_pos, nMode);
	}
	#endif
	return iRet;
}

int64_t SFSeek64(int fd, int64_t i_pos, int32_t nMode)
{
	int64_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	//FS_UNUSED(nMode);

	if (!pSFSeek64)
	{
		pSFSeek64 = (PFSFSeek64)GetFuncAddress(DLL_NAME, "SFSeek64");
	}

	if (!pSFSeek64)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFSeek64 not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFSeek64 not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFSeek64(fd, i_pos, nMode);
	}
	#endif
	return iRet;
}

//int SFSeek(int fd, uint64_t i_pos, int nMode)
size_t SFSeek(int fd, ssize_t i_pos, int nMode)
{
	size_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	//FS_UNUSED(nMode);
	
	if (!pSFSeek)
	{
		pSFSeek = (PFSFSeek)GetFuncAddress(DLL_NAME, "SFSeek");
	}
	
	if (!pSFSeek)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFSeek not Found \n");
    #else		
      #if defined( _WIN32 ) 
      MessageBoxA(0, "libFSShellC: SFSeek not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFSeek(fd, i_pos, nMode);
	}
	#endif
	return iRet;
}

uint32_t SFRead(int fd, uint8_t *p_buffer, uint32_t i_len)
{
	uint32_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFRead)
	{
		pSFRead = (PFSFRead)GetFuncAddress(DLL_NAME, "SFRead");
	}
	
	if (!pSFRead)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFRead not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFRead not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      LogDbg("libFSShellC: SFRead not Found");
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		//LogDbg("libFSShellC: pSFRead ....");
		iRet = pSFRead(fd, p_buffer, i_len);
	}
	#endif
	return iRet;
}

int SFReadv ( int fd, const struct iovec *p_iovec,
                        int i_blocks )
{
    int i_index, i_total = 0;
	size_t i_len;
    unsigned char *p_base;
    uint32_t i_bytes;

    for( i_index = i_blocks;
         i_index;
         i_index--, p_iovec++ )
    {
        i_len  = p_iovec->iov_len;
        p_base = p_iovec->iov_base;

        if( i_len <= 0 )
        {
            continue;
        }

        i_bytes = SFRead( fd, p_base, (uint32_t)i_len );


        if( i_bytes < 0 )
        {
            /* One of the reads failed, too bad.
             * We won't even bother returning the reads that went OK,
             * and as in the POSIX spec the file position is left
             * unspecified after a failure */
            return -1;
        }

        i_total += i_bytes;

        if( i_bytes != i_len )
        {
            /* We reached the end of the file or a signal interrupted
             * the read. Return a partial read. */
            /*int i_seek;

            i_seek = SFSeek( fd, i_total, 0 );
            if( i_seek < 0 )
            {
                return i_seek;
            }*/

            /* We have to return now so that i_pos isn't clobbered */
            return i_total;
        }
    }

    return i_total;
}

uint32_t SFWrite(int fd, uint8_t *p_buffer, uint32_t i_len)
{
	uint32_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFWrite)
	{
		pSFWrite = (PFSFWrite)GetFuncAddress(DLL_NAME, "SFWrite");
	}
	
	if (!pSFWrite)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFWrite not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFWrite not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFWrite(fd, p_buffer, i_len);
	}
	#endif
	return iRet;
}

int64_t SFGetSize(int fd)
{
	int64_t iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetSize)
	{
		pSFGetSize = (PFSFGetSize)GetFuncAddress(DLL_NAME, "SFGetSize");
	}
	
	if (!pSFGetSize)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetSize not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetSize not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFGetSize(fd);
	}
	#endif
	return iRet;
}

int SFSetSize(int fd, int64_t nSize)
{
	int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFSetSize)
		{
			pSFSetSize = (PFSFSetSize)GetFuncAddress(DLL_NAME, "SFSetSize");
		}

		if (!pSFSetSize)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFSetSize not Found \n");
      #else			
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFSetSize not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFSetSize(fd, nSize);
		}
		#endif
		return iRet;
}

int SFGetTime(int fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime)
{
	int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFGetTime)
		{
			pSFGetTime = (PFSFGetTime)GetFuncAddress(DLL_NAME, "SFGetTime");
		}

		if (!pSFGetTime)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFGetTime not Found \n");
      #else		
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFGetTime not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFGetTime(fd, nCreateTime, nModifyTime, nAccessTime);
		}
		#endif
		return iRet;
}

int SFSetTime(int fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime)
{
	int iRet = -1;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFSetTime)
		{
			pSFSetTime = (PFSFSetTime)GetFuncAddress(DLL_NAME, "SFSetTime");
		}

		if (!pSFSetTime)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFSetTime not Found \n");
      #else			
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFSetTime not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif   
		}
		else
		{
			iRet = pSFSetTime(fd, nCreateTime, nModifyTime, nAccessTime);
		}
		#endif
		return iRet;
}

int SFFindDirFile( const char *path, const char *file, char *filename )
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFFindDirFile)
	{
		pSFFindDirFile = (PFSFFindDirFile)GetFuncAddress(DLL_NAME, "SFFindDirFile");
	}
	
	if (!pSFFindDirFile)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFFindDirFile not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFFindDirFile not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  	
	}
	else
	{
		iRet = pSFFindDirFile(path, file, filename);
	}
	#endif
	return iRet;
}

int SFSetFileListSeparators( const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator)
{
	int iRet = -1;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFSetFileListSeparators)
	{
		pSFSetFileListSeparators = (PFSFSetFileListSeparators)GetFuncAddress(DLL_NAME, "SFSetFileListSeparators");
	}
	
	if (!pSFSetFileListSeparators)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFSetFileListSeparators not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFSetFileListSeparators not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif	
	  exit(1);
    #endif  	
	}
	else
	{
		iRet = pSFSetFileListSeparators(szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);
	}
	#endif
	return iRet;
}

//获取文件列表，
//0=22222       ----- 文件夹
//1=222.TXT   ------ 文件
int32_t SFGetFileListEx( const char *path, char **szFileList, int32_t * nCount)
{
	int32_t iRet = -101;
	*nCount = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFGetFileList)
	{
		pSFGetFileList = (PFSFGetFileList)GetFuncAddress(DLL_NAME, "SFGetFileList");
	}
	
	if (!pSFGetFileList)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFGetFileList not Found \n");
    #else	
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFGetFileList not Found", "libFSShellC", 0);
	  exit(1);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      //exit(1);
      #endif
	  return -102;
    #endif  	
	}
	else
	{
		int32_t nListLen;
		uint32_t nLen = 1024;
		char * szTmpList = (char *)malloc(nLen); *szFileList = szTmpList;
		memset(szTmpList, 0, nLen);
		nListLen = pSFGetFileList(path, szTmpList, nLen-1);
		if ((int32_t)nListLen >= 0)
		{
			//nListLen = 不包含结束符到字符数量
			if ((uint32_t)nListLen>(nLen-1))
			{
				free(szTmpList);
				nLen = (uint32_t)nListLen+1;
				szTmpList = (char *)malloc(nLen); *szFileList = szTmpList;
				memset(szTmpList, 0, nLen);
				nListLen = pSFGetFileList(path, szTmpList, nLen-1);
			}
			
			*nCount = nListLen;
			iRet = 0;
		} else {
			iRet = (int32_t)nListLen;
		}
	}
	#endif
	return iRet;
}

// linux/android 上 wchar_t是4字节的utf32，而SDK内部的unicode是utf16，为2字节，所以这里使用uint16_t代替
int32_t SFGetFileListExW( const uint16_t/*wchar_t*/ *path, uint16_t/*wchar_t*/ **szFileList, int32_t * nCount)
{
	int32_t iRet = -101;
	*nCount = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux )
	if (!pSFGetFileListW)
	{
		pSFGetFileListW = (PFSFGetFileListW)GetFuncAddress(DLL_NAME, "SFGetFileListW");
	}

	if (!pSFGetFileListW)
	{
	#if defined(__MATLAB__)
    	mexPrintf("libFSShellC: pSFGetFileListW not Found \n");
    #else
		#if defined( _WIN32 )
		MessageBoxA(0, "libFSShellC: pSFGetFileListW not Found", "libFSShellC", 0);
		//abort();
		exit(1);
		#endif
		#if defined( __ANDROID__ ) || defined( __linux )
		//exit(1);		
		#endif		
		return -102;
	#endif
	}
	else
	{
		int32_t nListLen;
		uint32_t nLen = 1024;
		uint16_t/*wchar_t*/ * szTmpList = (uint16_t *)malloc(nLen*sizeof(uint16_t)); *szFileList = szTmpList;
		memset(szTmpList, 0, nLen*sizeof(uint16_t));
		nListLen = pSFGetFileListW(path, szTmpList, nLen-1);
		if ((int32_t)nListLen >= 0)
		{
			//nListLen = 不包含结束符到字符数量
			if ((uint32_t)nListLen>(nLen-1))
			{
				free(szTmpList);
				nLen = (uint32_t)nListLen+1;
				szTmpList = (uint16_t *)malloc(nLen*sizeof(uint16_t)); *szFileList = szTmpList;
				memset(szTmpList, 0, nLen*sizeof(uint16_t));
				nListLen = pSFGetFileListW(path, szTmpList, nLen-1);
			}
            *nCount = nListLen;
            iRet = 0;
		} else {
		    iRet = nListLen;
		}

	}
	#endif
	return iRet;
}

int SFLogToTemp(const char * szLog)
{
	int iRet = 0;
	#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
	if (!pSFLogToTemp)
	{
		pSFLogToTemp = (PFSFLogToTemp)GetFuncAddress(DLL_NAME, "SFLogToTemp");
	}
	
	if (!pSFLogToTemp)
	{
    #if defined(__MATLAB__)
      mexPrintf("libFSShellC: SFLogToTemp not Found \n");
    #else		
      #if defined( _WIN32 )
      MessageBoxA(0, "libFSShellC: SFLogToTemp not Found", "libFSShellC", 0);
      #endif
      #if defined( __ANDROID__ ) || defined( __linux ) 
      #endif
	  exit(1);
    #endif  
	}
	else
	{
		iRet = pSFLogToTemp(szLog);
	}
	#endif
	return iRet;
}

int32_t SFSetLogFunc  (void * pFunc)
{
	int iRet = 0;
		#if defined( _WIN32 ) || defined( __ANDROID__ ) || defined( __linux ) 
		if (!pSFSetLogFunc)
		{
			pSFSetLogFunc = (PFSFSetLogFunc)GetFuncAddress(DLL_NAME, "SFSetLogFunc");
		}

		if (!pSFSetLogFunc)
		{
      #if defined(__MATLAB__)
        mexPrintf("libFSShellC: SFSetLogFunc not Found \n");
      #else				
        #if defined( _WIN32 )
        MessageBoxA(0, "libFSShellC: SFSetLogFunc not Found", "libFSShellC", 0);
        #endif
        #if defined( __ANDROID__ ) || defined( __linux ) 
        #endif
		exit(1);
      #endif  
		}
		else
		{
			iRet = pSFSetLogFunc(pFunc);
		}
		#endif
		return iRet;
}

