/*****************************************************************************
 * fsshellc_lib.h: file system shell access common header
 *****************************************************************************
 *****************************************************************************/
#ifndef FS_SHELLC_LIB_H
#define FS_SHELLC_LIB_H


// 查看gcc内置宏定义
// gcc -posix -E -dM - </dev/null
// gcc -dM -E - < /dev/null
// __BYTE_ORDER__==__ORDER_BIG_ENDIAN__

#if (defined(__mips__) || defined(mips) || defined(_mips))

  #if (defined(__mips64) || (__mips64==1) || (__mips == 64) || (_MIPS_SZLONG == 64) || defined(__LP64__) || (_MIPS_SZPTR == 64) )
    #if ((__MIPSEL__ == 1) || (MIPSEL == 1) || (_MIPSEL == 1) || (__MIPSEL == 1) || (__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__))
      #ifndef __mips64el__
      #define __mips64el__
      #endif
    #else
      #ifndef __mips64__
      #define __mips64__
      #endif
    #endif
  #else
    #if ((__MIPSEL__ == 1) || (MIPSEL == 1) || (_MIPSEL == 1) || (__MIPSEL == 1) || (__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__))
      #ifndef __mipsel__
      #define __mipsel__
      #endif
      #ifndef __mips32el__
      #define __mips32el__
      #endif      
    #else
      #ifndef __mips__
      #define __mips__
      #endif
      #ifndef __mips32__
      #define __mips32__
      #endif      
    #endif
  #endif

#endif

#if (defined(__loongarch__) || defined(_loongarch) )

#ifndef __loongarch__
#define __loongarch__
#endif

#if (defined(__loongarch64) || (__loongarch==64))
#ifndef __loongarch64__
#define __loongarch64__
#endif
#else
#ifndef __loongarch32__
#define __loongarch32__
#endif
#endif

#endif

#if (defined(__aarch64__) || defined(__aarch64__) || defined(__x86_64__) || defined(__mips64__) || defined(__mips64el__) || defined(__ppc64__) || defined(__loongarch64__) )
#define CPU_64Bit
#else
#define CPU_32Bit
#endif

#if defined( _WIN32 )
#include <sys/types.h>
#include <windows.h>

#ifdef _MSC_VER
	#if _MSC_VER <1400        //vc2003
	#define _DO_NOT_HAVE_S   //这个宏表示没有_s版，就是vc2003或者linux
	#endif
	// vs2008（含）以前版本
	#if (_MSC_VER<=1500)
		//vs2008 不兼容c99 不支持int32_t
		typedef signed char int8_t;
		typedef byte uint8_t;
		typedef short int16_t;
		typedef unsigned short uint16_t;
		typedef byte uint8_t;
		typedef __int32 int32_t; 
		typedef unsigned __int32 uint32_t; 
		typedef __int64 int64_t; 
		typedef unsigned __int64 uint64_t;  
		#ifndef  _WIN64
		//typedef uint32_t size_t;
		typedef int32_t ssize_t;
		#else
		//typedef uint64_t size_t;
		typedef int64_t ssize_t;
		#endif
		#define	__FS_IN_LINE_PROC__
		//#define	__FS_HAS_DIRENT_H	1
		//#define	__FS_HAS_STAT_BLOCK 1
		//#define __FS_HAS_FPOS_STRUCT 1
		//#define __FS_HAS_IOVEC 1
	#else 
		#include <stdint.h> 
		
		// VS2015(含)vs2017 vs2019没有dirent.h,
		// 应该也是没有dirent.h的，请确认后再修改
		#if (_MSC_VER<=1929) //(_MSC_VER<=1900) //|| (_MSC_VER<=1910) 
			#ifndef  _WIN64
			//typedef uint32_t size_t;
			typedef int32_t ssize_t;
			#else
			//typedef uint64_t size_t;
			typedef int64_t ssize_t;
			#endif		
			//#define	__FS_HAS_DIRENT_H	1
			//#define	__FS_HAS_STAT_BLOCK 1
			//#define __FS_HAS_FPOS_STRUCT 1
			//#define __FS_HAS_IOVEC 1
		#else 
			#include <dirent.h>
			#define	__FS_HAS_DIRENT_H	1
			#define	__FS_HAS_STAT_BLOCK 1
			//#define __FS_HAS_FPOS_STRUCT 1
			//#define __FS_HAS_IOVEC 1
		#endif
		
		// 支持inline
		#define	__FS_IN_LINE_PROC__	inline		
		
	#endif 

#else // win32下其他编译器(mingw ?)默认支持以下内容，但实际若不支持则需要修改

	#include <stdint.h>
	//#include <dirent.h>
	#include <assert.h>
	#include <errno.h>
	#include <stdio.h>
	#include <string.h>
	#include <sys/types.h>
	#include <sys/stat.h>
	#include <unistd.h>
	#define	__FS_IN_LINE_PROC__	inline
	//#define	__FS_HAS_DIRENT_H	1
	//#define	__FS_HAS_STAT_BLOCK 1
	//#define __FS_HAS_FPOS_STRUCT 1
	//#define __FS_HAS_IOVEC 1
	//这个宏表示没有_s版，就是vc2003或者linux
	#define _DO_NOT_HAVE_S


#endif

#endif


#if defined (__ANDROID__) || defined( __linux )
  #include <dirent.h>
  #include <assert.h>
  #include <errno.h>
  #include <stdio.h>
  #include <string.h>
  #include <sys/uio.h>
  #include <sys/types.h>
  #include <sys/stat.h>
  #include <unistd.h>

  #define	__FS_IN_LINE_PROC__	inline
  #define	__FS_HAS_DIRENT_H	1
  #define	__FS_HAS_STAT_BLOCK 1
#ifdef __MUSL__
#else
  #define __FS_HAS_FPOS_STRUCT 1
#endif
  #define __FS_HAS_IOVEC 1
  
  //这个宏表示没有_s版，就是vc2003或者linux
  #define _DO_NOT_HAVE_S

#endif

#if defined( __linux )
#include <stdlib.h>
#include <stdint.h>
#include <wchar.h>
#endif

//#include "fsmoduleloader.h"


#ifdef _DO_NOT_HAVE_S    //如果没有_s版的函数，则启动如下的替换宏
//#define sprintf_s(buffer,size,format, ...) sprintf(buffer,format,__VA_ARGS__)
#include <stdio.h>
#include <stdarg.h>

int sprintf_s(
   char *buffer,
   size_t sizeOfBuffer,
   const char *format ,...);    //这个比较特殊，需要真的去实现
#define memcpy_s(dest,num,src,count) memcpy(dest,src,count)
#define fprintf_s fprintf
#define _strdate_s(buf,num) _strdate(buf)
#define strcat_s(dest,num,src) strcat(dest,src)
#define fopen_s(pf,name,mode) *pf=fopen(name,mode)
#define strncpy_s(dest,num,src,count) strncpy(dest,src,count)
#define strcpy_s(dest,num,src) strcpy(dest,src)
#define localtime_s(tm,time) *tm=*localtime(time)
//#define _strdup strdup
//只支持十进制
#define _i64toa_s(num, szNum, len, base) sprintf(szNum, "%lld", (long long int)num)
#define _i64toa(num, szNum, base) sprintf(szNum, "%lld", (long long int)num)
#define _strtoi64 strtoll
#define _strtoi strtol
#endif


#define SUPPORT_WIDE_CHAR

typedef char	Char;
typedef Char	AnsiChar;
#ifdef SUPPORT_WIDE_CHAR
#ifdef _WIN32
typedef wchar_t	WideChar;
#else
// linux 上的 wchar_t 是utf32, 而SDK 里使用的是 utf16le，所以使用uint16_t代替
typedef uint16_t	WideChar;
#endif
#endif

typedef Char		*PChar;
#ifdef SUPPORT_WIDE_CHAR
typedef WideChar	*PWideChar;
#endif
typedef AnsiChar	*PAnsiChar;

/*#ifdef _MSC_VER
typedef signed char         INT8;
typedef signed short        INT16;
typedef signed int          INT32, *PINT32, Int32;
typedef signed __int64             INT64, *PINT64;
typedef unsigned char       UINT8, *PUINT8;
typedef unsigned short      UINT16, *PUINT16;
typedef unsigned int        UINT32, *PUINT32, UInt32;
typedef unsigned __int64    UINT64, *PUINT64;
#else
*/
typedef int8_t INT8;
typedef int16_t INT16;
typedef int32_t INT32;
typedef int64_t INT64;
typedef uint8_t UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
//#endif


typedef INT8 *PINT8;

typedef INT16 *PINT16;

typedef INT32 *PINT32;
typedef INT32 Int32;

typedef INT64 *PINT64;
typedef UINT8 *PUINT8;

typedef UINT16 *PUINT16;

typedef UINT32 *PUINT32;
typedef UINT32 UInt32;
typedef UINT64 *PUINT64;
typedef UINT64 UInt64;
typedef	UINT16 Word;

typedef	UINT64 UINT_BIG; //最大整型
typedef	UINT8 UINT_SMALL;  //最小整型
typedef	UINT16 WORD;


#ifdef _MSC_VER
	#if _WIN64
//typedef	INT64				INT;
typedef	UINT64				TFSHandle; //UINT;
	#else
//typedef	INT32				INT;
typedef	UINT32				TFSHandle; //UINT;
	#endif
#else
	#if defined(CPU_32Bit) 
//typedef	INT32				INT;
typedef	UINT32				TFSHandle; //UINT;
	#elif defined(CPU_64Bit)
//typedef	INT64				INT;
typedef	UINT64				TFSHandle; //UINT;
	#endif
#endif 

#if defined( _WIN32 )
#else
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t	ULONG;
typedef int64_t LONGLONG;
typedef uint64_t	ULONGLONG;

typedef uint8_t BYTE;
typedef void *PVOID;
typedef void *LPVOID;

typedef union _LARGE_INTEGER {
  struct {
    ULONG LowPart;
    LONG HighPart;
  } DUMMYSTRUCTNAME;
  struct {
    ULONG LowPart;
    LONG HighPart;
  } u;
  LONGLONG QuadPart;
} LARGE_INTEGER;

typedef TFSHandle HWND;

typedef PAnsiChar PCSTR;
typedef PWideChar PCWSTR;

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE  1
#endif

#ifndef __cplusplus
#ifndef false
#define false 0
#endif

#ifndef true
#define true  1
#endif
#endif

#define S_OK  0

#define MAX_PATH 1024

#endif


typedef PVOID				Pointer;

//typedef	UINT				*PUINT;

typedef	int					BOOL, LONGBOOL;
typedef	BYTE				Boolean, ByteBOOL; //System.LongBool;     //
typedef BYTE				*PByte;
typedef	LARGE_INTEGER		TLargeInteger,*PLargeInteger;




#define ERROR_CODE_SUCCESS  0

#if !defined( FS_UNUSED )
#define FS_UNUSED(x) (void)(x)
#endif

#ifndef __FS_HAS_IOVEC
// sys/uio.h
struct iovec
{
  void  *iov_base;
  size_t iov_len;
};
#define __FS_HAS_IOVEC 1
#endif

//*************************************************************************************
#if defined( _WIN32 ) || defined (__ANDROID__) || defined( __linux )

  // MATLAB MEX compiler define
  #if defined( MATLAB_MEX_FILE)
    #ifndef __MATLAB__
    #define __MATLAB__
    #endif
  #endif


  #if defined(__MATLAB__)
    #if defined( _WIN32 )
      #define SF_FUNC __stdcall 
      #ifdef _MSC_VER
        #if _WIN64
        #define DLL_NAME "libs\\x86_64\\fsshellc.dll"
        #else
        #define DLL_NAME "libs\\x86\\fsshellc.dll"
        #endif
      #else
        #if defined(__i386__) 
        #define DLL_NAME "libs\\x86\\fsshellc.dll"
        #elif defined(__arm__) 
        #define DLL_NAME "libs\\arm\\fsshellc.dll"
        #elif defined(__x86_64__)
        #define DLL_NAME "libs\\x86_64\\fsshellc.dll"
        #elif defined(__aarch64__)
        #define DLL_NAME "libs\\arm64\\fsshellc.dll"
        #endif
      #endif  
    #else  
      #define SF_FUNC     
      #if defined(__i386__)
      #define DLL_NAME "libs\\x86\\libfsshellc.so"
      #elif defined(__arm__) 
      #define DLL_NAME "libs\\arm\\libfsshellc.so"
      #elif defined(__x86_64__)
      #define DLL_NAME "libs\\x86_64\\libfsshellc.so"
      #elif defined(__aarch64__)
      #define DLL_NAME "libs\\arm64\\libfsshellc.so"
      #endif
    #endif  
  #else    
    #if defined( _WIN32 )
      #define SF_FUNC __stdcall
      #define DLL_NAME "fsshellc.dll"
    #else
      #define SF_FUNC 
      #define DLL_NAME "libfsshellc.so"
    #endif
  #endif


/*****************************************************************************/
/*    Device Information                                                     */
/*****************************************************************************/
  // 每个USB设备可能具备多个LUN，每个LUN对应于不同逻辑磁盘（分区），
  // 每个逻辑磁盘是可以再进行分区的（但WINDOWS对可移动磁盘只支持一个分区，所以一般讲的LUN也可以说成是分区）
struct TFSLUNInfo {
    uint32_t	m_DevLUN; //: UInt32;              // 设备原始LUN号
    uint32_t	m_SysLUN; //: UInt32;              // 系统当前LUN号
    uint32_t	m_Type; //: UInt32;                // 0: Invalid(End Of List) 1: CDROM  2: Public 3: Secure 4: Hidden
    uint8_t		m_Path[4]; //: array[0..4-1] of BYTE; // AnsiChar  -> Windows: G:\ or Android/Unix: WORD(BYTE0-BYTE1)->busnum WORD(BYTE2-BYTE3)->devaddr
    uint32_t	m_PermReadOnly; //: UInt32;        // permanent write protect //0-Not Used 1-ReadOnly 2-ReadWrite
    uint32_t	m_TempReadOnly; //: UInt32;        // Temporary write protect //0-Not Used 1-ReadOnly 2-ReadWrite
    uint64_t	m_Size; //: UInt64;
    uint64_t	m_BuiltInSize; //: UInt64;         // 内置大小：某些分区需要先显示一个只读且预先内置文件的普通区（作为交换区），密码验证后才切换为实际容量的分区
};

struct TFSLUNInfoList {
	struct TFSLUNInfo	m_List[8];
};

#ifdef __cplusplus
typedef TFSLUNInfoList _TFSLUNInfoList;
typedef _TFSLUNInfoList* PFSLUNInfoList;
#endif

struct TFSLUNReadOnlyInfo {
    uint32_t	m_DevLUN; //: UInt32;              // 设备原始LUN号
    int32_t		m_ReadOnly; //: BOOL;
};

struct TFSLUNReadOnlyInfoList {
	struct TFSLUNReadOnlyInfo	m_List[8]; //= array[0..8-1] of TFSLUNReadOnlyInfo;
};

// driver mode
// linux上 驱动模式说明:
// 0 - 使用libusb.so代替系统驱动，使用过程中将卸载分区，使用不方便，但兼容性较好;  特别说明: 20221125 - SZU113设备在该模式下不再卸载分区
// 1 - 使用系统SCSI驱动模式，使用过程中支持挂载分区，但因部分系统不支持转发特殊指令(如redhat5.5)，兼容性较差
//     特别说明: 20230420 使用sg设备，通过光盘区访问设备不需要ROOT权限，通过公开区或安全区访问设备则仍然需要ROOT权限
#define  DRIVER_USB  0
#define  DRIVER_USB_SCSI  1
// 2 - android jar 专用模式，Windows中的WinUSB模式，浏览器中的WebUSB模式
#define  DRIVER_USB_DEVFS  2
#define  DRIVER_USB_WINUSB  2
#define  DRIVER_USB_WEBUSB  2

#ifdef __MUSL__
typedef uint32_t (SF_FUNC *PFSFInitMuslSystem)();
#endif

typedef uint32_t (SF_FUNC *PFSFGetLastError)();
typedef int32_t (SF_FUNC *PFSFDiskSetDriverMode)(int32_t nDriverMode);
typedef int32_t (SF_FUNC *PFSFDiskGetCount)();
typedef int32_t (SF_FUNC *PFSFDiskGetCountByID)(uint16_t wVID, uint16_t wPID);
 
typedef int32_t (SF_FUNC *PFSFDiskSetUSBTransHelper)(size_t helper_control_transfer, size_t helper_bulk_transfer);

typedef int32_t (SF_FUNC *PFSFDiskGetDrives)(char * szDrives, int32_t nBufferLength);

typedef int32_t (SF_FUNC *PFSFDiskGetConnectionAddress)(const char * szPermissionDrive, uint32_t * nBusNum, uint32_t * nDevAddr);

typedef int32_t (SF_FUNC *PFSFDiskGetSN)(const char * szPermissionDrive, char * szSerial, int32_t nBufferLength);
typedef int32_t (SF_FUNC *PFSFDiskGetCapacity)(const char * szPermissionDrive, int64_t * nSize);
typedef int32_t (SF_FUNC *PFSFDiskGetLUNInfoList)(const char * szPermissionDrive, struct TFSLUNInfoList * aLUNInfoList);
typedef int32_t (SF_FUNC *PFSFDiskSetLUNReadOnly)(const char * szPermissionDrive, struct TFSLUNReadOnlyInfoList * aLUNReadOnlyInfoList, int32_t bTemp);

typedef int32_t (SF_FUNC *PFSFDiskOpen)(const char * szPermissionDrive, const char * szPwd);
typedef int32_t (SF_FUNC *PFSFDiskOpenAsUser)(const char * szPermissionDrive, const char * szUser, const char * szPwd);
typedef int32_t (SF_FUNC *PFSFDiskClose)();
typedef int32_t (SF_FUNC *PFSFDiskSetPassword)(const char * szNewPwd);
typedef int32_t (SF_FUNC* PFSFDiskUpdateCDROM)(const char* szPermissionDrive, const char* szISOFile, void* pCallBack, size_t pCustomData);
typedef int32_t (SF_FUNC* PFSFDiskUpdateCDROMWithFileHandle)(const char* szPermissionDrive, size_t hISOFile, void* pCallBack, size_t pCustomData);

typedef int32_t (SF_FUNC* PFSFCommonAreaReadBuffer)(const char * szPermissionDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);
typedef int32_t (SF_FUNC* PFSFCommonAreaWriteBuffer)(const char * szPermissionDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);

typedef int32_t (SF_FUNC *PFSFGetCapacity)(const char * szRootDir, int64_t * nTotalSize, int64_t * nFreeSize);
typedef int32_t (SF_FUNC *PFSFFormat)(const char * szRoot);

typedef int32_t (SF_FUNC *PFSFNewDir)(const char * szDir);
typedef int32_t (SF_FUNC *PFSFRemoveDir)(const char * szDir);

typedef int32_t (SF_FUNC *PFSFCreate)(const char * szFileName);
typedef int32_t (SF_FUNC *PFSFOpenReadOnly)(const char * szFileName);
typedef int32_t (SF_FUNC *PFSFOpen)(const char * szFileName);
typedef int32_t (SF_FUNC *PFSFOpenW)(const uint16_t/*w_char*/ * szFileName);
typedef int32_t (SF_FUNC *PFSFOpenAsDir)(const char * szDirName);
typedef int32_t (SF_FUNC *PFSFClose)(int32_t fd);
typedef int32_t (SF_FUNC *PFSFDelete)(const char * szFileName);
typedef int32_t (SF_FUNC *PFSFRename)(const char * szOldName, const char * szNewName);
typedef uint32_t (SF_FUNC *PFSFGetAttr)(int32_t fd);
typedef uint32_t (SF_FUNC *PFSFGetAttrEx)(const char * szFileName);
typedef size_t (SF_FUNC *PFSFSeek)(int32_t fd, ssize_t i_pos, int32_t i_mode);
typedef uint32_t (SF_FUNC *PFSFSeek32)(int32_t fd, int32_t i_pos, int32_t i_mode);
typedef int64_t (SF_FUNC *PFSFSeek64)(int32_t fd, int64_t i_pos, int32_t i_mode);
typedef uint32_t (SF_FUNC *PFSFRead)(int32_t fd, uint8_t *p_buffer, uint32_t i_len);
typedef uint32_t (SF_FUNC *PFSFWrite)(int32_t fd, uint8_t *p_buffer, uint32_t i_len);
typedef int64_t (SF_FUNC *PFSFGetSize)(int32_t fd);
typedef int32_t (SF_FUNC *PFSFSetSize)(int32_t fd, int64_t nSize);
typedef int32_t (SF_FUNC *PFSFGetTime)(int32_t fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime);
typedef int32_t (SF_FUNC *PFSFSetTime)(int32_t fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime);
typedef int32_t (SF_FUNC *PFSFFindDirFile)( const char *path, const char *file, char *filename);
typedef int32_t (SF_FUNC *PFSFSetFileListSeparators)( const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int32_t (SF_FUNC *PFSFGetFileList)( const char *path, char *szList, uint32_t i_len);
typedef int32_t (SF_FUNC *PFSFGetFileListW)( const uint16_t/*wchar_t*/ *path, uint16_t/*wchar_t*/ *szList, uint32_t i_len);

typedef int32_t (SF_FUNC *PFSFLogToTemp)(const char * szLog);

typedef int32_t (SF_FUNC *PFSFSetLogFunc)(void * pFunc);

/*
#ifdef __MUSL__
extern PFSFInitMuslSystem pSFInitMuslSystem;
#endif

extern PFSFGetLastError pSFGetLastError;

extern PFSFDiskSetDriverMode pSFDiskSetDriverMode;
extern PFSFDiskGetCount pSFDiskGetCount;
extern PFSFDiskGetCountByID pSFDiskGetCountByID;

extern PFSFDiskSetUSBTransHelper pSFDiskSetUSBTransHelper;
extern PFSFDiskGetDrives pSFDiskGetDrives;
extern PFSFDiskGetConnectionAddress pSFDiskGetConnectionAddress;
extern PFSFDiskGetSN pSFDiskGetSN;
extern PFSFDiskGetCapacity pSFDiskGetCapacity;

extern PFSFDiskGetLUNInfoList pSFDiskGetLUNInfoList;
extern PFSFDiskSetLUNReadOnly pSFDiskSetLUNReadOnly;

extern PFSFDiskOpen pSFDiskOpen;
extern PFSFDiskOpenAsUser pSFDiskOpenAsUser; 
extern PFSFDiskClose pSFDiskClose;
extern PFSFDiskSetPassword pSFDiskSetPassword;

extern PFSFDiskUpdateCDROM pSFDiskUpdateCDROM;
extern PFSFDiskUpdateCDROMWithFileHandle pSFDiskUpdateCDROMWithFileHandle;

extern PFSFCommonAreaReadBuffer pSFCommonAreaReadBuffer;
extern PFSFCommonAreaWriteBuffer pSFCommonAreaWriteBuffer;

extern PFSFGetCapacity pSFGetCapacity;
extern PFSFFormat pSFFormat;

extern PFSFOpen pSFOpen;
extern PFSFOpenW pSFOpenW;
extern PFSFOpenAsDir pSFOpenAsDir;
extern PFSFClose pSFClose;
extern PFSFGetAttr pSFGetAttr;
extern PFSFGetAttrEx pSFGetAttrEx;
extern PFSFSeek pSFSeek;
extern PFSFRead pSFRead;
extern PFSFWrite pSFWrite;
extern PFSFGetSize pSFGetSize;
extern PFSFFindDirFile pSFFindDirFile;
extern PFSFSetFileListSeparators pSFSetFileListSeparators;
extern PFSFGetFileList pSFGetFileList;
extern PFSFGetFileListW pSFGetFileListW;
extern PFSFLogToTemp pSFLogToTemp;
*/

#endif

#ifdef __cplusplus
extern "C" {
#endif

extern char * SFGetVersion();
extern char * SFTest();

#ifdef __MUSL__
extern void SFInitMuslSystem();
#endif

extern uint32_t SFGetLastError();
extern int SFDiskSetDriverMode(int nDriverMode);
extern int SFDiskGetCount();
extern int SFDiskGetCountByID(uint16_t wVID, uint16_t wPID);

extern int SFDiskSetUSBTransHelper(size_t helper_control_transfer, size_t helper_bulk_transfer);

extern int SFDiskGetDrives(char * szDrives, int nBufferLength);
extern int SFDiskGetConnectionAddress(const char * szDrive, uint32_t * nBusNum, uint32_t * nDevAddr);
extern int SFDiskGetSN(const char * szDrive, char * szSerial, int32_t nBufferLength);
extern int SFDiskGetCapacity(const char * szDrive, int64_t * nSize);
extern int SFDiskGetLUNInfoList(const char * szDrive, struct TFSLUNInfoList * aLUNInfoList);
extern int SFDiskSetLUNReadOnly(const char * szDrive, struct TFSLUNReadOnlyInfoList * aLUNReadOnlyInfoList, int32_t bTemp);

extern int SFDiskOpen(const char * szDrive, const char * szPwd );
extern int SFDiskOpenAsUser(const char * szDrive,  const char * szUser, const char * szPwd );
extern int SFDiskClose();
extern int SFDiskSetPassword(const char * szNewPwd);

extern int SFDiskUpdateCDROM(const char * szDrive, const char * szISOFile, void * pCallBack, size_t pCustomData);
extern int SFDiskUpdateCDROMWithFileHandle(const char * szDrive, size_t hISOFile, void * pCallBack, size_t pCustomData);

extern int SFCommonAreaReadBuffer(const char * szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);
extern int SFCommonAreaWriteBuffer(const char * szDrive, int64_t nOffset, uint8_t *p_buffer, uint32_t i_len, uint32_t* i_retlen);


extern int SFGetCapacity(const char * szRootDir, int64_t * nTotalSize, int64_t * nFreeSize);
extern int SFFormat(const char * szRootDir);


extern int SFNewDir(const char * szDir, ...);
extern int SFRemoveDir(const char * szDir, ...);

extern int SFCreate(const char * szFileName, ...);
extern int SFOpenReadOnly(const char * szFileName, ...);
extern int SFOpen(const char * szFileName, ...);
extern int SFOpenW(const uint16_t/*wchar_t*/ * szFileName, ...);
extern int SFOpenAsDir(const char * szDirName, ...);
extern int SFClose(int fd);
extern int SFDelete(const char * szFileName);
extern int SFRename(const char * szOldName, const char * szNewName);
extern uint32_t SFGetAttr(int fd);
extern uint32_t SFGetAttrEx(const char * szFileName);
extern size_t SFSeek(int fd, ssize_t i_pos, int nMode);
extern uint32_t SFSeek32(int fd, int32_t i_pos, int nMode);
extern int64_t SFSeek64(int fd, int64_t i_pos, int nMode);
extern uint32_t SFRead(int fd, uint8_t *p_buffer, uint32_t i_len);
extern int SFReadv ( int fd, const struct iovec *p_iovec, int i_blocks );
extern uint32_t SFWrite(int fd, const uint8_t *p_buffer, uint32_t i_len);
extern int64_t SFGetSize(int fd);
extern int SFSetSize(int fd, int64_t nSize);
extern int SFGetTime(int fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime);
extern int SFSetTime(int fd, int64_t * nCreateTime, int64_t * nModifyTime, int64_t * nAccessTime);
extern int SFFindDirFile( const char *path, const char *file, char *filename );
extern int SFSetFileListSeparators( const char *szDirHead, const char *szFileHead, const char *szHeadNameSeparator, const char *szItemSeparator);
extern int32_t SFGetFileListEx( const char *path, char **szFileList, int32_t * nCount);
extern int32_t SFGetFileListExW( const uint16_t/*wchar_t*/ *path, uint16_t/*wchar_t*/ **szFileList, int32_t * nCount);
extern int SFLogToTemp(const char * szLog);
extern int32_t SFSetLogFunc  (void * pFunc);

#ifdef __cplusplus
}
#endif

#define FILE_POINTER_INVALID ((uint32_t)-1)
//#define FILE_ATTR_INVALID 0xFFFFFFFF
#define FILE_ATTR_INVALID ((uint32_t)-1)
#define FILE_ATTR_DIR	0x00000010

static __FS_IN_LINE_PROC__ int IsFileAttribute(uint32_t dwAttr)
{
	if ((dwAttr != FILE_ATTR_INVALID) && ((dwAttr & FILE_ATTR_DIR) != FILE_ATTR_DIR))
		return 1;
	else
		return 0;
}

static __FS_IN_LINE_PROC__ int IsDirectoryAttribute(uint32_t dwAttr)
{
	if ((dwAttr != FILE_ATTR_INVALID) && ((dwAttr & FILE_ATTR_DIR) == FILE_ATTR_DIR))
		return 1;
	else
		return 0;
}

static __FS_IN_LINE_PROC__ int IsValidfd(int fd)
{
	if (fd < -1000 || fd >0)
		return 1;
	else
		return 0;  
}

#endif
