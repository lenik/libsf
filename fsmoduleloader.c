
#ifdef _MSC_VER
#pragma warning(once:4996)
#endif

#include <sys/types.h>

#if defined (__ANDROID__)
#else
#if defined (__linux) 
#include <dirent.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include <stddef.h>
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h> 
#include <stdlib.h>
#endif
#endif

#ifdef INCLUDE_RELATE_PATH
#include "../include/fsmoduleloader.h"
#else
#include "fsmoduleloader.h"
#endif

#if defined( __ANDROID__ )
#include <dirent.h>
#include <dlfcn.h> 
#include <android/log.h>
#endif

#if defined( __ANDROID__ )
#define LogCat(prio, szTag ,  szText)   __android_log_write(prio, szTag, szText)
#define LogDbg(szText)  LogCat(ANDROID_LOG_DEBUG, "fsmoduleloader.c ", szText)

#else

#if defined( __linux )
#define LINUX_LOG_DEBUG "linux_log_debug"
#define LogCat(prio, szTag ,  szText)   printf("%s	%s	%s \n", prio, szTag, szText)
#define LogDbg(szText)  LogCat(LINUX_LOG_DEBUG, "FSModuleLoader.c ", szText)
#endif

#endif

// 由外部指定路径，NodeJS脚本运行时插件(fsshellc_njs.node)位置和FSShellC.dll位置可能不同，需要单独设置
#ifdef _WIN32
wchar_t g_FSLibPath[1024] = { 0 }; //unicode
#else
char g_FSLibPath[1024] = { 0 }; //utf8
#endif

#if defined (_WIN32) 

HMODULE hDLL;

static void LogCat(int prio, const char* szTag, const char* szText) 
{
	char* szLog;
	int nLen = (int)strlen((const char *)szText)+(int)strlen((const char *)szTag);
	szLog = (char*)malloc(nLen+32);
	sprintf(szLog, "%s : %s \n", szTag, szText);
	//printf(szLog);
	OutputDebugStringA(szLog);
	free(szLog);
}
static void LogDbg(const char* szText) 
{
	LogCat(1, "FSModuleLoader.c", szText);
}
#endif

#if defined (__ANDROID__) || defined( __linux )

//根据地址，查找所对应模块到信息
static inline int32_t dladdr_ex(void* Lib, struct dl_info_t* info)
{
	FILE *fp;
	char ch;
	//#if defined(__x86_64__) || defined(__arrch64__) 
	size_t a1, a2, curbase;
	//#endif	
	//#if defined(__i386__) || defined(__arm__) 
	//uint32_t a1, a2, curbase;
	//#endif
	char *p;
	char *pp;
	int nMaxCnt=0;
	int nCurCnt=0;
	int32_t Result=0;
	char *s=NULL;
	char *ss=NULL;
	char curnode[1024]={0};

	//char sLogStr[256]={0};

	//sprintf(sLogStr, "dladdr_ex Lib=%u 0x%8x", (uint32_t)(Lib), (uint32_t)(Lib));
	//LogDbg(sLogStr);

	if (info == NULL)
	goto end;

	curbase=0;
	fp = fopen("/proc/self/maps", "rt");

	//LogDbg("dladdr_ex 0");

	if (fp == NULL)
	goto end;

	//LogDbg("dladdr_ex 1");

	ch = fgetc(fp);
	while ((uint8_t)ch != (uint8_t)EOF)
	{		

		//LogDbg("dladdr_ex 2");

		// Read the address range info
		nMaxCnt = 1024;
		nCurCnt = 0;
		if (ss != NULL) 
			free( ss );
		ss = (char*) malloc(nMaxCnt);
		if (ss==NULL)
		{
			break;
		}
		memset(ss, 0, nMaxCnt);
		p = ss;
		pp= p;
		*pp = ch; //保留第一个字符
		pp++;
		nCurCnt++;
		//扫描一行
		while ( ((uint8_t)ch != (uint8_t)EOF) && ( ch != '\n'))
		{
			ch = fgetc(fp);
			*pp = ch;
			pp++;
			nCurCnt++;
			if (nCurCnt==nMaxCnt)
			{
				ss = (char*)realloc(ss, nMaxCnt+1024);
				if (ss==NULL)
				  goto end;
				nMaxCnt = nMaxCnt + 1024;
				p = ss;
				pp= p;
				pp= pp+nCurCnt;
			}
		}
		
		//LogDbg("dladdr_ex 3");
		//LogDbg(ss);


		// Starting address
		pp=p;
		while (*p!='-' && *p!='\0')
			p++;

		*p = '\0';
		
		s = pp;
		a1 = strtoul(s, NULL, 16);
		if (a1 > 0)
		{
			// Ending address
			p++;
			pp=p;
			while (*p > ' ')
				p++;
			*p = '\0';
			
			s = pp;
			a2 = strtoul(s, NULL, 16);

			if (a2 > 0)
			{
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip perms
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip offset
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip dev
				while (*p <= ' ') p++;  // Whitespace
				// inode
				pp=p;
				while (*p > ' ')
				  p++;
				*p = '\0';

				s = pp;

				if (strcmp(s, "0")!=0)
				{
					if (strcmp(s, curnode)!=0)
					{
						strcpy((char*)(&curnode[0]), s);
						curbase=a1;
					}
					
					//sprintf(sLogStr, "a1=0x%8x a2=0x%8x", (uint32_t)(a1), (uint32_t)(a2));
					//LogDbg(sLogStr);

					//if (((uint32_t)(Lib) >= a1) && ((uint32_t)(Lib) < a2))
					if (((size_t)(Lib) >= a1) && ((size_t)(Lib) < a2))
					{						
						//LogDbg("dladdr_ex 4");
						while (*p <= ' ') p++;  // Whitespace						
						// File name
						if (*p == '/')
						{
							strcpy(info->dli_fname, p);
							//去掉最后的空格
							int nLen = strlen(info->dli_fname);
							while (nLen>0) 
							{
								//if (info->dli_fname[nLen]==(char)0x00 || info->dli_fname[nLen]==' ')
								if (info->dli_fname[nLen]<=' ')
									info->dli_fname[nLen] = (char)0x00;
								else
									break;
								nLen--;
							}		
					
							//LogDbg("dladdr_ex 5");
							//LogDbg(info->dli_fname);
							//LogDbg("dladdr_ex 6");

							info->dli_fbase=(void *)(curbase);
							info->dli_sname=NULL;
							info->dli_saddr=NULL;
							Result = 1;
							break;
						}
					}
				}
			}
		}
		ch = fgetc(fp);
	}
	fclose(fp);

end:
	if (ss!=NULL)
		free(ss);
	return Result;
}

static const char* strstri(const char* str, const char* subStr)
{
	int len = strlen(subStr);
	if(len == 0)
	{
		return NULL;
	}
	
	while(*str)
	{
		if(strncasecmp(str, subStr, len) == 0)
		{
			return str;
		}
		++str;
	}
	return NULL;
}

//根据名称查找是否已经加载
static inline int32_t dlname(const char* sName, struct dl_info_t * info)
{
	FILE *fp;
	char ch;
	//uint32_t a1, a2, curbase;
	size_t a1, a2, curbase;
	char *p;
	char *pp;
	int nMaxCnt=0;
	int nCurCnt=0;
	int nIndex = 0;
	int32_t Result=0;
	char *s=NULL;
	char *ss=NULL;
	char curnode[1024]={0};
	
	if (info == NULL)
	goto end;

	curbase=0;
	fp = fopen("/proc/self/maps", "rt");

	if (fp == NULL)
	goto end;
	
	ch = fgetc(fp);
	while ((uint8_t)ch != (uint8_t)EOF)
	{
		nIndex++;
		// Read the address range info
		nMaxCnt = 1024;
		nCurCnt = 0;
		if (ss != NULL) 
			free( ss );
		ss = (char*) malloc(nMaxCnt);
		if (ss==NULL)
		{
			break;
		}
		memset(ss, 0, nMaxCnt);
		p = ss;
		pp= p;
		*pp = ch; //保留第一个字符
		pp++;
		nCurCnt++;
		//扫描一行
		while ( ((uint8_t)ch != (uint8_t)EOF) && ( ch != '\n'))
		{
			ch = fgetc(fp);
			*pp = ch;
			pp++;
			nCurCnt++;
			if (nCurCnt==nMaxCnt)
			{
				ss = (char*)realloc(ss, nMaxCnt+1024);
				if (ss==NULL)
				  goto end;
				nMaxCnt = nMaxCnt + 1024;
				p = ss;
				pp= p;
				pp= pp+nCurCnt;
			}
		}
		// Starting address
		pp=p;
		while (*p!='-' && *p!='\0')
			p++;

		*p = '\0';

		s = pp;
		a1 = strtoul(s, NULL, 16);
		if (a1 > 0)
		{
			// Ending address
			p++;
			pp=p;
			while (*p > ' ')
				p++;
			*p = '\0';

			s = pp;
			a2 = strtoul(s, NULL, 16);

			if (a2 > 0)
			{
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip perms
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip offset
				while (*p <= ' ') p++;  // Whitespace
				while (*p > ' ') p++;   // Skip dev
				while (*p <= ' ') p++;  // Whitespace
				// inode
				pp=p;
				while (*p > ' ')
				  p++;
				*p = '\0';

				s = pp;

				if (strcmp(s, "0")!=0)
				{
					if (strcmp(s, curnode)!=0)
					{
						strcpy((char*)(&curnode[0]), s);
						curbase=a1;
					}

					while (*p <= ' ') p++;  // Whitespace
					// File name
					if (*p == '/')
					{						
						if (strstri(p, sName) != NULL)
						{
							strcpy(info->dli_fname, p);
							//去掉最后的空格
							int nLen = strlen(info->dli_fname);
							while (nLen>0) 
							{
								//if (info->dli_fname[nLen]==(char)0x00 || info->dli_fname[nLen]<=' ')
								if (info->dli_fname[nLen]<=' ')
									info->dli_fname[nLen] = (char)0x00;
								else
									break;
								nLen--;
							}
							//strcpy(info->dli_fname, pfilename2);
							info->dli_fbase=(void *)(curbase);
							info->dli_sname=NULL;
							info->dli_saddr=NULL;
							Result = 1;
							break;						
						}
					}
				}
			}
		}
		ch = fgetc(fp);
	}
	fclose(fp);

end:
	if (ss!=NULL)
		free(ss);
	return Result;
} 


typedef char* ( *PFGetModuleFileName)();

char* GetModuleFileName()
{
	struct dl_info_t dlinfo; 
	PFGetModuleFileName pf;
	pf =GetModuleFileName; 
	dlinfo.dli_fname = (char*)malloc(1024);
	dladdr_ex((void*)pf, &dlinfo);
	//LogDbg("GetModuleFileName-->dlinfo.dli_fname");
	//LogDbg(dlinfo.dli_fname);
	return dlinfo.dli_fname;
}

size_t GetModuleHandle(const char* ModuleName)
{
	size_t nResult=0;
	struct dl_info_t dlinfo; 
	dlinfo.dli_fname = (char*)malloc(1024);
	dlinfo.dli_fbase = NULL;
	dlname(ModuleName, &dlinfo);
	if (dlinfo.dli_fbase !=NULL)
	{
		//nResult = (uint32_t)dlinfo.dli_fbase;
		nResult = (size_t)dlopen(dlinfo.dli_fname, RTLD_LOCAL); //RTLD_LAZY {$IFDEF ANDROID}RTLD_LOCAL{$ELSE !ANDROID}RTLD_NOLOAD{$ENDIF ANDROID}));
		if (nResult != 0)
			dlclose((void*)nResult);	
	}
	free(dlinfo.dli_fname);	
	return nResult; //(uint32_t)(dlinfo.dli_fbase);   
}

size_t GetModuleHandleA(const char* ModuleName)
{
	return GetModuleHandle(ModuleName);
}

size_t LoadLibraryA(const char* ModuleName)
{
	size_t Result = 0;	
	char* sName= NULL;

	//printf("g_FSLibPath=%s \r\n", g_FSLibPath);

	int nLen = strlen(g_FSLibPath);
	if (nLen > 0) {
		sName = malloc(nLen+strlen(ModuleName)+16);
		strcpy(sName, g_FSLibPath);
		if (sName[nLen - 1] != '/')
		{
			sName[nLen + 0] = '/';
			sName[nLen + 1] = (char)0x00;
		} else {
		}
		//printf("sName=%s \r\n", sName);
		strcat(sName, ModuleName);
	}
	else {
		sName = GetModuleFileName();
	}
	
	#if defined( __linux ) 
	//printf("LoadLibraryA CurrentPath=%s \r\n", sName);
	#endif
	if (sName != NULL)
	{
		char * szTmp=NULL;
		int nLen = strlen(sName);
		int nCnt = 0;
		szTmp = &sName[nLen];
		while ((*szTmp != '/') && (szTmp!=sName))
		{
			szTmp--;
			nCnt++;
		}		

		char* szPath=malloc(1024);
		sName[nLen-nCnt] =(char)0x00;
		strcpy(szPath, sName);
		free(sName);

		nLen = strlen(szPath);
		if (szPath[nLen-1]!='/')
		{
			szPath[nLen+0] = '/';
			szPath[nLen+1] = (char)0x00;
		}
		strcat(szPath, ModuleName);
		//LogDbg("dlopen-->");
		//LogDbg(ModuleName);
		//LogDbg(szPath);
		#if defined( __linux ) 
		//printf("dlopen Begin %s \r\n", szPath);
		#endif
		Result = (size_t)dlopen(szPath, RTLD_LAZY);
		free(szPath);
		#if defined( __linux ) 
		//printf("dlopen - %s \r\n", dlerror()); 
		//printf("dlopen End Result=%u \r\n", Result);
		#endif
	}
	return Result;
}

void* GetProcAddress(HMODULE hLib, const char * sFunc)
{
	return dlsym((void *)hLib, sFunc); 
}

void FreeLibrary(HMODULE hLib)
{
	dlclose((void*)hLib);
}
#endif

#if defined( _WIN32 ) 
static char* ChangeFileName(char * szOldPath, char * szNewName) 
{
		char* szPath;
		char * szTmp=NULL;
		size_t nLen = strlen(szOldPath);
		int nCnt = 0;
		szTmp = &szOldPath[nLen];
		while ((*szTmp != '\\') && (szTmp!=szOldPath))
		{
			szTmp--;
			nCnt++;
		}		

		szPath=(char*)malloc(nLen+strlen(szNewName));
		szOldPath[nLen-nCnt] =(char)0x00;
		strcpy(szPath, szOldPath);

		nLen = strlen(szPath);
		if (szPath[nLen-1]!='\\')
		{
			szPath[nLen+0] = '\\';
			szPath[nLen+1] = (char)0x00;
		}
		strcat(szPath, szNewName);

		return szPath;
}

static wchar_t* ChangeFileNameW(wchar_t* szOldPath, wchar_t* szNewName)
{
	wchar_t* szPath;
	wchar_t* szTmp = NULL;
	size_t nLen = wcslen(szOldPath);
	int nCnt = 0;
	szTmp = &szOldPath[nLen];
	while ((*szTmp != '\\') && (szTmp != szOldPath))
	{
		szTmp--;
		nCnt++;
	}

	szPath = (wchar_t*)malloc((nLen + wcslen(szNewName))*2);
	szOldPath[nLen - nCnt] = (wchar_t)0x00;
	wcscpy(szPath, szOldPath);

	nLen = wcslen(szPath);
	if (szPath[nLen - 1] != '\\')
	{
		szPath[nLen + 0] = '\\';
		szPath[nLen + 1] = (wchar_t)0x00;
	}
	wcscat(szPath, szNewName);

	return szPath;
}
#endif

void FreeLib(const char* szLibName)
{
	GetFuncAddress(szLibName, NULL);
}

#if defined( _WIN32 ) 
void FreeLibW(const wchar_t* szLibNameW)
{
	GetFuncAddressW(szLibNameW, NULL);
}
#endif

void * GetFuncAddress(const char* szLibName, const char* szFunc)
{
#if defined( _WIN32 ) 
	char* szFSLibPath = NULL;
	char* szSrcLibPath;
	char* szDesLibPath;
#endif
	HMODULE hLib;
	void * pRet = NULL;
	//LogDbg("GetFuncAddress 00");
	//printf("GetFuncAddress szLibName=%s szFunc=%s \r\n", szLibName, szFunc);

	hLib = (HMODULE)GetModuleHandleA(szLibName);
#if defined( _WIN32 ) 
	if (hLib<(HMODULE)32)
#else
	if (hLib == (HMODULE)0)
#endif
	{
		//LogDbg("GetFuncAddress 01");
#if defined( _WIN32 )				
		//printf("GetFuncAddress 01");

		//char cDef = '?';
		//BOOL bUsedDefChar = FALSE;
		int nLenS = WideCharToMultiByte(CP_ACP, 0, g_FSLibPath, -1, NULL, 0, NULL, NULL);//&cDef, &bUsedDefChar);
		if (nLenS > 0) {
			szFSLibPath = (char*)malloc((nLenS + 1));
			memset(szFSLibPath, 0, (nLenS + 1));
			WideCharToMultiByte(CP_ACP, 0, g_FSLibPath, -1, szFSLibPath, nLenS, NULL, NULL);//&cDef, &bUsedDefChar);
		}
		//printf("GetFuncAddress 02");
		DWORD nLen = (DWORD)strlen(szFSLibPath);
		//printf("GetFuncAddress 03");
		if (nLen == 0) {
			nLen = MAX_PATH;
			szSrcLibPath = (char*)malloc((int)nLen);
			nLen = GetModuleFileNameA(hDLL, szSrcLibPath, MAX_PATH);
			if (nLen > MAX_PATH) {
				free(szSrcLibPath);
				szSrcLibPath = (char*)malloc((int)(nLen + 1));
				GetModuleFileNameA(hDLL, szSrcLibPath, MAX_PATH);
			}
			szDesLibPath = ChangeFileName(szSrcLibPath, (char*)szLibName);
		} else {
			szSrcLibPath = NULL;
			szDesLibPath = malloc(nLen + strlen(szLibName) + 16);
			strcpy(szDesLibPath, szFSLibPath);
			if (szDesLibPath[nLen - 1] != '\\') {
				szDesLibPath[nLen + 0] = '\\';
				szDesLibPath[nLen + 1] = (char)0x00;
			}
			strcat(szDesLibPath, szLibName);
		}
		if (szFSLibPath!=NULL)
			free(szFSLibPath);
		
		//LogDbg(szDesLibPath);

		hLib = (HMODULE)LoadLibraryA(szDesLibPath);

		if (NULL != szDesLibPath) free(szDesLibPath);
		if (NULL != szSrcLibPath) free(szSrcLibPath);
#else
		hLib = (HMODULE)LoadLibraryA(szLibName);
#endif
	

	}

#if defined( _WIN32 ) 
	if (hLib>=(HMODULE)32)
#else
	if (hLib != (HMODULE)0)
#endif
	{

		if (szFunc == NULL) {
			FreeLibrary(hLib);
			return NULL;
		}

		//LogDbg("GetFuncAddress 02");
		pRet = (void *)GetProcAddress(hLib, szFunc);
	}
	//LogDbg("GetFuncAddress 03");
	return pRet;
}


#if defined( _WIN32 ) 
void* GetFuncAddressW(const wchar_t* szLibNameW, const char* szFunc)
{
//#if defined( _WIN32 ) 
	wchar_t* szSrcLibPathW;
	wchar_t* szDesLibPathW;
//#endif
	HMODULE hLib;
	void* pRet = NULL;
	//LogDbg("GetFuncAddressW 00");

	hLib = (HMODULE)GetModuleHandleW(szLibNameW);
//#if defined( _WIN32 ) 
	if (hLib < (HMODULE)32)
//#endif
	{
		//LogDbg("GetFuncAddressW 01");
//#if defined( _WIN32 )		

		DWORD nLen = (DWORD)wcslen(g_FSLibPath);
		if (nLen == 0) {
			nLen = MAX_PATH;
			szSrcLibPathW = (wchar_t*)malloc((int)nLen * 2);
			nLen = GetModuleFileNameW(hDLL, szSrcLibPathW, MAX_PATH);
			if (nLen > MAX_PATH) {
				free(szSrcLibPathW);
				szSrcLibPathW = (wchar_t*)malloc((int)(nLen + 1) * 2);
				GetModuleFileNameW(hDLL, szSrcLibPathW, MAX_PATH);
			}
			szDesLibPathW = ChangeFileNameW(szSrcLibPathW, (wchar_t*)szLibNameW);
		}
		else {
			szSrcLibPathW = NULL;
			szDesLibPathW = (wchar_t*)malloc((nLen + wcslen(szLibNameW) + 16)*2);
			wcscpy(szDesLibPathW, g_FSLibPath);
			if (szDesLibPathW[nLen - 1] != '\\') {
				szDesLibPathW[nLen + 0] = '\\';
				szDesLibPathW[nLen + 1] = (wchar_t)0x00;
			}
			wcscat(szDesLibPathW, szLibNameW);
		}
		//LogDbgW(szDesLibPathW);

		hLib = (HMODULE)LoadLibraryW(szDesLibPathW);

		if (NULL != szDesLibPathW) free(szDesLibPathW);
		if (NULL != szSrcLibPathW) free(szSrcLibPathW);

//#endif


	}

//#if defined( _WIN32 ) 
	if (hLib >= (HMODULE)32)
//#endif
	{
		if (szFunc == NULL) {
			//OutputDebugStringA("GetFuncAddressW 3 ");
			FreeLibrary(hLib);
			//OutputDebugStringA("GetFuncAddressW 4 ");
			return NULL;
		}
		//LogDbg("GetFuncAddressW 02");
		pRet = (void*)GetProcAddress(hLib, szFunc);
	}
	//LogDbg("GetFuncAddressW 03");
	return pRet;
}
#endif