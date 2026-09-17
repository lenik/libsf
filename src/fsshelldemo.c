/*
 * Copyright (C) 2016 Shenzhen Seczure Technology Co., Ltd.
 *
 */
#ifdef _MSC_VER
#pragma warning(once:4996)
#endif

#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _MSC_VER
#ifdef _WIN32
#include <io.h>
#include <tchar.h>
#include <locale.h>
#endif
#endif

#ifndef _WIN32
#include <pthread.h>
#endif

#if defined (__ANDROID__) || defined( __linux )
#include "fsshell_helper.h"
#endif
#include "fsshell_c.h"
#include "config.h"
#include <bas/locale/i18n.h>
#include <bas/proc/env.h>

#if defined( __ANDROID__ )
#include <android/log.h>
#endif

#if defined( __ANDROID__ )
#define LogCat(prio, szTag ,  szText)   __android_log_write(prio, szTag, szText)
#define LogDbg(szText)  LogCat(ANDROID_LOG_DEBUG, "FSShellDemo.c ", szText)
#endif

#if defined( __linux )
#define LINUX_LOG_DEBUG "linux_log_debug"
#define LogCat(prio, szTag ,  szText)   printf("%s  %s  %s", prio, szTag, szText)
#define LogDbg(szText)  LogCat(LINUX_LOG_DEBUG, "FSShellDemo.c ", szText)
#endif




extern int SFGetFileList(const char *path, const char *szList, int i_len);

extern int SFDiskUpdateCDROM(const char* szDrive, const char *ISOFile, void* pCallBack, size_t pCustomData);

int32_t SFGetFileListEx( const char *path, char **szFileList, int32_t * nCount)
{
	int32_t iRet = -101;
	*nCount = 0;
	
    int32_t nListLen;
    uint32_t nLen = 1024;
    char * szTmpList = (char *)malloc(nLen); *szFileList = szTmpList;
    memset(szTmpList, 0, nLen);
    nListLen = SFGetFileList(path, szTmpList, nLen-1);
    if ((int32_t)nListLen >= 0)
    {
        //nListLen = 不包含结束符到字符数量
        if ((uint32_t)nListLen>(nLen-1))
        {
            free(szTmpList);
            nLen = (uint32_t)nListLen+1;
            szTmpList = (char *)malloc(nLen); *szFileList = szTmpList;
            memset(szTmpList, 0, nLen);
            nListLen = SFGetFileList(path, szTmpList, nLen-1);
        }
        
        *nCount = nListLen;
        iRet = 0;
    } else {
        iRet = (int32_t)nListLen;
    }
	return iRet;
}



char getInputOption()
{
  char nOption;

  fflush(stdout);

  nOption = (char)getchar();

  //  按下回车后会缓存在字符缓冲区中当作下一次getchar的直接返回值，这里再调用一次避免下一次直接返回

  if (nOption!='\n') {
  fflush(stdout);

    while (getchar() != '\n') 
    fflush(stdout);
  }
  return nOption;
}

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
    if (szPath[nLen]!='\\')
    {
      szPath[nLen+0] = '\\';
      szPath[nLen+1] = (char)0x00;
    }
    strcat(szPath, szNewName);

    return szPath;
}
#endif

//********************************************************************
#ifndef _WIN32
void WriteLargeFile(void)
{
  int nErr;
  int fd_local, fd;
  int n_len_max;
  int n_len_write;
  int n_len_total;
  int n_len; 
  char* s_buf;
  //struct stat v_stat;
  char nOption;
  
  fd_local = -1;
  fd = -1;  
  
  printf("\n- Do you want to test write Large File: 0:\\TEST_large.TXT \n . - press Enter to skip(Y or [N])\n");

  nOption = getInputOption();

  if (nOption=='Y' || nOption=='y') {
  
    nErr = fsshell_access("0:\\TEST_large.TXT", F_OK); printf("fsshell_access=%d \n", nErr); 
    if (nErr==0) { // file is exists
       printf("\n- delete File: 0:\\TEST_large.TXT ? \n- press Enter to skip([Y] or N)\n");
       nOption = getInputOption();
       if (nOption=='N' || nOption=='n') 
       {} else{
         nErr = fsshell_remove("0:\\TEST_large.TXT"); printf("fsshell_remove=%d \n", nErr); 
       }
    }
  
  
    fd_local = open("/dev/urandom", O_RDONLY);
    if (fd_local == -1) {
      printf("open dev urandom fail nErr=%d \n", errno);
      goto close_file;
    }
    
    fd = fsshell_creat("0:\\TEST_large.TXT"); printf("fsshell_creat=0x%08x \n", fd); 
    if (fd==-1) {
      nErr = (int)SFGetLastError();
      printf("fsshell_creat fail err=%d \n", nErr); 
      goto close_file;    
    }
    
    
    n_len_total = 0;
    // 每次读取64KB数据
    n_len_max = 64*1024;
    s_buf = (char*)malloc(n_len_max);
    memset(s_buf, 0, n_len_max);
    while (1)
    {
      n_len = read(fd_local, (void *)(s_buf), n_len_max); 
      if (n_len>0) {
        n_len_write = fsshell_write(fd, (void *)(s_buf), n_len); 
        if (n_len_write==-1 || n_len_write!=n_len) {
          nErr = (int)SFGetLastError();
          printf("fsshell_write fail, err=%d \n", nErr);
          break;
        }
      }

      n_len_total = n_len_total + n_len;

      if (n_len<n_len_max)
        break;
        
      if (n_len_total % (1024*1024)  == 64*1024)  {
        if (n_len_total> 1024*1024)
          printf("fsshell_write SIZE = %.2f MB \n", (double)n_len_total/(1024*1024)); 
      }   
      // 测试128MB数据
      if (n_len_total>=128*1024*1024) 
        break;
    }
    free(s_buf);
    
    printf("WriteLargeFile: n_len_total=%d MB\n", n_len_total/(1024*1024)); 
  }

close_file:
  if (fd != -1) {
    nErr = fsshell_close(fd); 
    printf("WriteLargeFile: fsshell_close=%d \n", nErr); 
  }
  if (fd_local != -1) {
    close(fd_local); 
  }

  return;
  
}
#endif


#ifndef _WIN32
void ExportFileToTmp(char * sFSPath, char* sName)
{
  int nErr;
  int fd;
  int fd_local;
  mode_t f_attrib;

  int n_len_max;
  int n_len_read;
  int n_len;
  char sz_tmp[260]; 
  char* s_buf;
  struct stat v_stat;

  fd_local = -1;
    // open a exists file
    fd = fsshell_open(sFSPath, O_RDWR); printf("ExportFileToTmp: fsshell_open=0x%08x FSShell.dll \n", fd); 
    if (fd==-1)
      return;
    nErr = fsshell_fstat(fd, &v_stat); printf("ExportFileToTmp: fsshell_stat=%d \n", nErr); 
    if (nErr!=0) {
      goto close_file;
    }

    memset(sz_tmp, 0, 260);
    strcat(sz_tmp, "/tmp/");
    strcat(sz_tmp, sName);

    f_attrib = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH; 
    fd_local = open(sz_tmp, O_RDWR | O_TRUNC);
    if (fd_local==-1) {
      fd_local = open(sz_tmp, O_RDWR | O_CREAT, f_attrib);
      if (fd_local==-1) {
        printf("ExportFileToTmp: FAIL open=%s \n", sz_tmp); 
        //fd_local = creat(sz_tmp, O_RDWR | O_CREAT|O_TRUNC);
        goto close_file;
      }
    }

    printf("ExportFileToTmp: fsshell_read begin fd_local=%d \n", fd_local);

    n_len_read = 0;
    // 每次读取64KB数据
    n_len_max = 64*1024;
    s_buf = (char*)malloc(n_len_max);
    memset(s_buf, 0, n_len_max);
    while (1)
    {
      n_len = fsshell_read(fd, (void *)(s_buf), n_len_max); 
      if (n_len>0)
        write(fd_local, (void *)(s_buf), n_len); 

      n_len_read = n_len_read + n_len;

      if (n_len<n_len_max)
        break;
    }
    free(s_buf);

    printf("ExportFileToTmp: fsshell_read=%d \n", n_len_read);

close_file:
  if (fd != -1) {
    nErr = fsshell_close(fd); 
    printf("ExportFileToTmp: fsshell_close=%d \n", nErr); 
  }
  if (fd_local != -1) {
    close(fd_local); 
  }

  return;
}
#endif

#define TEST_FILE_MultiThread_DIR "0:\\TEST_MultiThread"
#define TEST_FILE_MultiThread_ALL "0:\\TEST_MultiThread\\TEST_MT.TXT"
#define TEST_FILE_MultiThread_PER "0:\\TEST_MultiThread\\TEST_MT_%d.TXT"

#if defined( _WIN32 )
#else
pthread_mutex_t mutex;
#endif

LONG g_ThreadCnt;


#if defined( _WIN32 )
DWORD
#else
void *
#endif
SF_FUNC MultiThreadReadWriteFile_Thread(void* param)
{
  int nErr;
  int nThreadIdx;
  LONG nThreadCnt;
  int i;
  int fd;
  int n_len_max;
  int n_len_write;
  int n_len;
  int n_pos;
  char* s_file_thread = NULL;
  char* s_buf;
  //struct stat v_stat;
  
  nThreadIdx = (int)((size_t)param);
  
  fd = -1; 
  
  printf("MultiThreadReadWriteFile: BEGIN ThreadId=%d\r\n", nThreadIdx);
  
  //1. 多个线程【分段】操作同一个文件(预先创建好的文件)
  nErr = fsshell_access(TEST_FILE_MultiThread_ALL, F_OK); printf("MultiThreadReadWriteFile: ALL fsshell_access=%d \n", nErr); 
  if (nErr==0) {
    fd = fsshell_open(TEST_FILE_MultiThread_ALL, O_RDWR);
    if (fd==-1) {
      nErr = (int)SFGetLastError();
      printf("MultiThreadReadWriteFile: ALL ThreadId=%d, fsshell_open fail err=%d \n", nThreadIdx, nErr); 
      goto close_file;    
    }
    // 将640KB文件分成10段，总共10个线程，每个线程按顺序分段操作64KB数据
    n_pos = (int)fsshell_lseek(fd, 64*1024*nThreadIdx, SEEK_SET);
    n_len_max = 64*1024;
    s_buf = (char*)malloc(n_len_max);
    memset(s_buf, (char)((int)'a'+nThreadIdx), n_len_max);
    n_len_write = fsshell_write(fd, (void *)(s_buf), n_len_max);
    if (n_len_write==-1 || n_len_write!=n_len_max) {
      nErr = (int)SFGetLastError();
      printf("fsshell_write fail, err=%d \n", nErr);
    }
    n_len = n_len_write;
    free(s_buf);
    fsshell_close(fd);
    fd = -1;
    printf("MultiThreadReadWriteFile: ALL ThreadId=%d, fsshell_write n_pos=%d n_len=%d \n", nThreadIdx, n_pos, n_len);
  }
  
  //2. 每个线程操作单独一个文件
  s_file_thread = (char*)malloc(512);
  if (s_file_thread == NULL) {
    goto close_file;    
  }
  memset(s_file_thread, 0, 512);
  sprintf(s_file_thread, TEST_FILE_MultiThread_PER, nThreadIdx);
  fd = fsshell_creat(s_file_thread); printf("MultiThreadReadWriteFile: PER ThreadId=%d, fsshell_creat=0x%08x \n", nThreadIdx, fd); 
  if (fd==-1) {
    nErr = (int)SFGetLastError();
    printf("MultiThreadReadWriteFile: PER ThreadId=%d, fsshell_creat fail err=%d \n", nThreadIdx, nErr); 
    goto close_file;    
  }  
  n_len = 0;
  n_len_max = 64*1024;
  s_buf = (char*)malloc(n_len_max);
  for (i=0;i<10;i++) {
    memset(s_buf, (char)((int)'0'+i), n_len_max);
    n_len_write = fsshell_write(fd, (void *)(s_buf), n_len_max);
    if (n_len_write>0)
      n_len = n_len + n_len_write;      
    if (n_len_write==-1 || n_len_write!=n_len_max) {
      nErr = (int)SFGetLastError();
      printf("fsshell_write fail, err=%d \n", nErr);
    }
  }
  free(s_buf);
  fsshell_close(fd);
  fd = -1;
  printf("MultiThreadReadWriteFile: PER ThreadId=%d, fsshell_write n_len=%d \n", nThreadIdx, n_len);
  
  
close_file:
  if (fd != -1) {
    nErr = fsshell_close(fd); 
    printf("MultiThreadReadWriteFile: ThreadId=%d, fsshell_close=%d \n", nThreadIdx, nErr); 
  }
  
  if (s_file_thread != NULL)
    free(s_file_thread);
  
	#if defined( _WIN32 )
	nThreadCnt = InterlockedDecrement(&g_ThreadCnt);
	#else
	nThreadCnt = 0;
	pthread_mutex_lock(&mutex);
	g_ThreadCnt--;
	nThreadCnt = g_ThreadCnt;
	pthread_mutex_unlock(&mutex);
	#endif

	printf("MultiThreadReadWriteFile: END ThreadId=%d, nThreadCnt=%d  \r\n", nThreadIdx, nThreadCnt);

	#if defined( _WIN32 )
	return 0;
	#else
	return NULL;
	#endif
}

void MultiThreadReadWriteFile()
{
  int nErr;
  char nOption;
  size_t nThreadIdx;
  int i;
  int fd;
  int file_size;
  char* s_buf;
  int n_len_max;
  
  printf("\n");
  printf("****** fsshell_file_x multi-thread Read-Write File demo *******\n");
  printf("\n");
  
  printf("\n- Do you want to test multi-thread Read-Write File: 0:\\TEST_MultiThread\\*.TXT \n . - press Enter to skip(Y or [N])\n");

  nOption = getInputOption();

  if (nOption=='Y' || nOption=='y') {
		
		#if defined( _WIN32 )
		HANDLE hThreads[10]={NULL};
		#else
		pthread_t hThreads[10]={(pthread_t)NULL};
		LONG nThreadCnt = 0;
		#endif

		fsshell_mkdir(TEST_FILE_MultiThread_DIR, 0666);
		if ((errno!=0) && (errno!=EEXIST)) {
		  nErr = (int)SFGetLastError();
      printf("fsshell_mkdir fail errno=%d, nErr=%d \n", errno, nErr);
      return ;
		}
		
		// 预先创建好多线程共同操作的文件
		fd = -1;
		nErr = fsshell_access(TEST_FILE_MultiThread_ALL, F_OK); printf("fsshell_access=%d \n", nErr); 
    if (nErr==0) {
      fd = fsshell_open(TEST_FILE_MultiThread_ALL, O_RDWR);
    } else {
      fd = fsshell_creat(TEST_FILE_MultiThread_ALL);
    }
    if (fd==-1) {
      nErr = (int)SFGetLastError();
      printf("fsshell_open or fsshell_creat fail errno=%d, err=%d \n", errno, nErr); 
      return ;
    }
    // 设置文件大小为 640KB
    file_size = (int)fsshell_lseek(fd, 0, SEEK_END);
    if (file_size != 640*1024)
      fsshell_ftruncate(fd, 640*1024);
    fsshell_close(fd);
    
		
  	#if defined( _WIN32 )
		#else	
		pthread_mutex_init(&mutex, NULL);
		#endif

		g_ThreadCnt = 0;
		for (i=0;i<10;i++) {
		  nThreadIdx = (size_t)i;
			#if defined( _WIN32 )
			InterlockedIncrement(&g_ThreadCnt);
			hThreads[i] = CreateThread(NULL, 0, MultiThreadReadWriteFile_Thread, (LPVOID)(nThreadIdx), CREATE_SUSPENDED, NULL);
			#else
			pthread_mutex_lock(&mutex);
			g_ThreadCnt++;
			pthread_mutex_unlock(&mutex);
			pthread_create(&hThreads[i], NULL, MultiThreadReadWriteFile_Thread, (LPVOID)(nThreadIdx));
			#endif
		}

		for (i=0;i<10;i++) {
			#if defined( _WIN32 )	
			ResumeThread(hThreads[i]);
			CloseHandle(hThreads[i]);
			#else
			pthread_detach(hThreads[i]);
			#endif
		}
		
		// wait for all threads finish ( g_ThreadCnt==0 )
		#if defined( _WIN32 )		
		while (InterlockedExchangeAdd(&g_ThreadCnt, 0)!=0) {
			Sleep(10);
		}
		#else
		while (TRUE) {
			pthread_mutex_lock(&mutex);
			nThreadCnt = g_ThreadCnt;
			pthread_mutex_unlock(&mutex);

			if (nThreadCnt<=0)
				break;
			usleep(10*1000*1); //wait 10 msec
		}
		pthread_mutex_destroy(&mutex);
		#endif
  }
}


void EnumDir(char* sDir)
{
  int nErr;
  struct stat v_stat;
#ifdef _WIN32
  int nLen;
  wchar_t * szNameW;
#endif
  
  static char dot[] =".", dotdot[] ="..";
  FS_DIR *dirp;
  struct dirent *dp;

  dirp = fsshell_opendir(sDir);
  if (dirp == NULL) {
    nErr = (int)SFGetLastError();
    printf("fsshell_opendir fail errno=%d, nErr=%d \n", errno, nErr); 
    //goto close_disk;
  return ;  
  }
  printf("fsshell_opendir %s list: \n", sDir); 
  while ((dp = fsshell_readdir(dirp)) != NULL) {
    if ( strcmp(dp->d_name, dot)
         && strcmp(dp->d_name, dotdot) ) {
      if (dp->d_type == DT_DIR) {
#ifdef _WIN32
        // WIN32 需要转换UTF8编码到UNICODE 或MultiByte ANSI
        nLen = MultiByteToWideChar(CP_UTF8, 0, dp->d_name, -1, NULL, 0);
        if (nLen>0) {
          szNameW = (wchar_t *)malloc((nLen+1)*2);
          memset(szNameW, 0, (nLen+1)*2);
          MultiByteToWideChar(CP_UTF8, 0, dp->d_name, -1, szNameW, nLen);

          //#ifdef UNICODE
          _tsetlocale ( LC_ALL, TEXT("chs")); // 设置命令行支持显示unicode简体中文，其他语言需自行设置
          //#endif
          (void)wprintf(L"dir: %s \n", szNameW);

          free(szNameW);
        }
#else
        (void)printf("dir: %s \n", dp->d_name);
#endif
      }

      if (dp->d_type == DT_REG) {
        char szPath[260];
        memset(szPath, 0, 260);
        strcat(szPath, sDir);
        //(void)printf("szPath 0: %s \n", szPath);
        strcat(szPath, dp->d_name);
        //(void)printf("szPath 1: %s \n", szPath);
        if (fsshell_stat(szPath, &v_stat)==0) {

#ifdef _WIN32

          // WIN32 需要转换UTF8编码到UNICODE 或MultiByte ANSI
          nLen = MultiByteToWideChar(CP_UTF8, 0, dp->d_name, -1, NULL, 0);
          if (nLen>0) {
            szNameW = (wchar_t *)malloc((nLen+1)*2);
            memset(szNameW, 0, (nLen+1)*2);

            MultiByteToWideChar(CP_UTF8, 0, dp->d_name, -1, szNameW, nLen);
            //#ifdef UNICODE
            _tsetlocale ( LC_ALL, TEXT("chs")); // 设置命令行支持显示unicode简体中文，其他语言需自行设置
            //#endif
            if(sizeof(off_t)==4)
              (void)wprintf(L"file: %s size=%d \n", szNameW, (int)v_stat.st_size);
            else if(sizeof(off_t)==8)
              (void)wprintf(L"file: %s size=%ld \n", szNameW, v_stat.st_size);

            free(szNameW);
          }
#else
          if(sizeof(off_t)==4)
            (void)printf("file: %s size=%d \n", dp->d_name, (int)v_stat.st_size);
          else if(sizeof(off_t)==8)
            (void)printf("file: %s size=%lld \n", dp->d_name, (long long int)v_stat.st_size);
#endif   
        } else {
          nErr = (int)SFGetLastError();
          printf("fsshell_stat fail %s, errno=%d, nErr=%d \n", szPath, errno, nErr); 
        }
        //break;
      }
    }
  }
  nErr = fsshell_closedir(dirp); printf("fsshell_closedir=%d \n", nErr); 

  return ;
}


void RemoveFiles(char* sDir, char* skey) 
{
  int nErr;
  int nRemoveCnt;
  int nTotalCnt;
  
  static char dot[] =".", dotdot[] ="..";
  FS_DIR *dirp;
  struct dirent *dp;

  dirp = fsshell_opendir(sDir);
  if (dirp == NULL) {
    printf("fsshell_opendir fail nErr=%d \n", errno); 
    return ; 
  }
  
  
  nRemoveCnt = 0;
  nTotalCnt = 0;
  
  while ((dp = fsshell_readdir(dirp)) != NULL) {
    if ( strcmp(dp->d_name, dot)
         && strcmp(dp->d_name, dotdot) ) {
             
      if (dp->d_type == DT_DIR)
        ;//printf("dir: %s \n", dp->d_name);
      if (dp->d_type == DT_REG) {
        char szPath[260];
        memset(szPath, 0, 260);
        strcat(szPath, sDir);

        strcat(szPath, dp->d_name);
        
        //printf("file: %s \n", szPath);
        
        if (strstr(szPath, skey) != NULL) {
          printf("removing szPath : %s \n", szPath);
          nErr = fsshell_remove(szPath);
          printf("fsshell_remove=%d \n", nErr);           
          if (nErr == 0)
            nRemoveCnt++;
        }
        nTotalCnt++;
      }
    }
  }
  nErr = fsshell_closedir(dirp); printf("fsshell_closedir=%d \n", nErr); 
  
  printf("remove finished total: %d removed: %d \n", nTotalCnt, nRemoveCnt); 

  return ;
}


#define FUNC_TEST_ZH_CN 1
#if FUNC_TEST_ZH_CN

#define TEST_FILE  "0:\\TEST-中文.TXT"

#ifdef _WIN32

//#ifdef _MSC_VER

BYTE bHas_UTF8_Inited=FALSE;
char TEST_FILE_UTF8[512]={0};

void Init_TEST_FILE() 
{
	int nLen;
	char* szNameW;
	BOOL bUseDef=FALSE;

	if (!bHas_UTF8_Inited) {
        //MSVC WIN32 需要转换MultiByte ANSI转换为UTF8编码才能给API调用
		nLen = MultiByteToWideChar(CP_ACP, 0, TEST_FILE, -1, NULL, 0);
        if (nLen>0) {
			szNameW = (wchar_t *)malloc((nLen+1)*2);
			memset(szNameW, 0, (nLen+1)*2);
			MultiByteToWideChar(CP_ACP, 0, TEST_FILE, -1, szNameW, nLen);


			nLen = WideCharToMultiByte(CP_UTF8, 0, szNameW, -1, NULL, 0, "?", &bUseDef);
			if (nLen>0) {
				WideCharToMultiByte(CP_UTF8, 0, szNameW, -1, TEST_FILE_UTF8, 512, "?", &bUseDef);
				bHas_UTF8_Inited = TRUE;
			}

			free(szNameW);
        }
	}
}

char* CONVERT_UTF8(char* sStr)
{
	Init_TEST_FILE();
	return TEST_FILE_UTF8;
}

//#else
// MingW 默认编码使用UTF8?
//#define CONVERT_UTF8
//#endif

#else
#define CONVERT_UTF8(x) x
#endif
#else
#define TEST_FILE  "0:\\TEST.TXT"
#define CONVERT_UTF8(x)	x
#endif

//******************************************************************
// 隐藏区文件系统相关功能的示例
// file system sample

int FS_Sample(void)
{
  int nErr;
  int nRetry;
  int64_t nCapacityTotal;
  int64_t nCapacityFree;
  int fd;
  int n_len;
  char* s_buf;
  struct stat v_stat;
  char szDrive[4]={0, ':', 0, 0};
  char nOption;
    
#ifdef _WIN32
  int nBufferLength = 64;
  char * szDrives = (char*)malloc(nBufferLength); 

  memset(szDrives, 0, nBufferLength);
  nBufferLength = SFDiskGetDrives(szDrives, nBufferLength);
  if (nBufferLength == 0) {
    printf("SFDiskGetDrives FAIL! \n");
    return 0;
  }
  // 取第一个盘符

  szDrive[0] = szDrives[0];

  free(szDrives);

#else
  // Drive-> base from A to Z (simulate drive letter by fsshell module inside, for compatible with Windows version code)
  szDrive[0] = 'A';
#endif

  nErr = SFDiskOpen(szDrive, "123456"); 
  printf("SFDiskOpen=%d \n", nErr); 
  //if (nErr!=1105) {
    // re-try (maybe: wait for usb-fs instance ready or mount done)
    nRetry = 10;
    while (nErr!=0) {
#ifdef _WIN32
      Sleep(1000);
#else
      usleep(1000*1000*1); //wait 1 sec
#endif
      nErr = SFDiskOpen(szDrive/*"A:"*/, "123456"); printf("SFDiskOpen=%d nRetry=%d\n", nErr, nRetry); 
      nRetry--;
      if (nRetry<=0)
        break;
      //if (nErr==1105) {
      //  printf("password error! \n");
      //  break;
      //}
    }
  //}

  if (nErr!=0) 
    goto end_proc;

  
  printf("\n");
  printf("\n");
  
  printf("\n");
  printf("****** fsshell_partition_info *******\n");
  nErr = SFGetCapacity("0:\\", &nCapacityTotal, &nCapacityFree);
  printf("\n");
  printf("SFDiskGetCapacity=%d total_capacity=%lld ( %llu MB), free_capacity=%lld ( %llu MB)\n", nErr, 
    (long long int)nCapacityTotal, 
    (long long unsigned int)((uint64_t)nCapacityTotal/(1024*1024)),
    (long long int)nCapacityFree, 
    (long long unsigned int)((uint64_t)nCapacityFree/(1024*1024))
    );

  //EnumDir("0:\\");

  printf("\n");
  printf("****** fsshell_file_x demo *******\n");
  printf("\n");
  
  // delete file 
  nErr = fsshell_access(CONVERT_UTF8(TEST_FILE), F_OK); printf("fsshell_access=%d \n", nErr); 
  if (nErr==0) { // file is exists
     nErr = fsshell_remove(CONVERT_UTF8(TEST_FILE)); printf("fsshell_remove=%d \n", nErr); 
  }

  // create file : call fsshell_open or fsshell_creat to force-create a file.
  //fd = fsshell_open(CONVERT_UTF8(TEST_FILE), O_WRONLY | O_CREAT | O_TRUNC, 0666); printf("fsshell_open(%s)=0x%08x \n", TEST_FILE, fd); 
  fd = fsshell_open(CONVERT_UTF8(TEST_FILE), O_WRONLY | O_CREAT | O_TRUNC); printf("fsshell_open(%s)=0x%08x \n", TEST_FILE, fd); 
  //fd = fsshell_creat(CONVERT_UTF8(TEST_FILE)); printf("fsshell_creat(%s)=0x%08x \n", TEST_FILE, fd); 
  if (fd==-1)
    goto close_disk;
  
  // write a string input file
  s_buf = (char*)"123456789qwerty";
  n_len = (int)fsshell_write(fd, (const void *)(s_buf), strlen(s_buf)); printf("fsshell_write=%d \n", n_len); 

  // get file status
  nErr = fsshell_fstat(fd, &v_stat); printf("fsshell_stat=%d \n", nErr); 
  if (nErr!=0) 
    goto close_file; 

  if(sizeof(off_t)==4)
    printf("fsshell_stat.st_size=%d \n", (int)v_stat.st_size);
  else if(sizeof(off_t)==8)
    printf("fsshell_stat.st_size=%lld \n", (long long int)v_stat.st_size); 
  nErr = fsshell_close(fd); fd = -1; printf("fsshell_close=%d \n", nErr); 
  
  
  if (v_stat.st_size>0) {

    // open an exists file
    fd = fsshell_open(CONVERT_UTF8(TEST_FILE), O_RDWR); printf("fsshell_open=0x%08x \n", fd); 
    if (fd==-1)
      goto close_disk;
    //printf("fsshell_read 0...v_stat.st_size=%d \n", (int)v_stat.st_size); 
    // read data from file
    s_buf = (char*)malloc((int)v_stat.st_size+1);
    //printf("fsshell_read 1...v_stat.st_size=%d \n", (int)v_stat.st_size);
    memset(s_buf, 0, (int)v_stat.st_size+1);
    //printf("fsshell_read 2... \n"); 
    n_len = (int)fsshell_read(fd, (void *)(s_buf), v_stat.st_size); printf("fsshell_read=%d \n", n_len);
    printf("%s \n", s_buf);
    free(s_buf);
  }

  //ExportFileToTmp("0:\\FSShell.dll", "FSShell.dll");
  
close_file:
  if (fd != -1) {
    nErr = fsshell_close(fd); 
    printf("fsshell_close=%d \n", nErr); 
  }  
  
  // test delete file after creation and written
  nErr = fsshell_access(CONVERT_UTF8(TEST_FILE), F_OK); printf("fsshell_access=%d \n", nErr); 
  // file is exists
  if (nErr==0) { 
    printf("\n- delete File: %s ? \n- press Enter to skip(Y or [N])\n", TEST_FILE);
    nOption = getInputOption();
    if (nOption=='Y' || nOption=='y') {
      nErr = fsshell_remove(CONVERT_UTF8(TEST_FILE)); printf("fsshell_remove=%d \n", nErr); 
    }
  }
  
  MultiThreadReadWriteFile(); 
  
#ifndef _WIN32
  WriteLargeFile();
#endif

  printf("\n");
  printf("****** fsshell_file_x remove files demo *******\n");
  printf("\n");
  RemoveFiles("0:\\remove_test\\", ".txt");  

  printf("\n");
  printf("****** fsshell_dir_x demo *******\n");
  printf("\n");
  EnumDir("0:\\");
  printf("\n");

  printf("\n- Format FS partition: 0:\\ ? \n- press Enter to skip(Y or [N])\n");
  printf("\n");
  
  nOption = getInputOption();
  if (nOption=='Y' || nOption=='y') {
    nErr = SFFormat("0:\\"); 
    if (nErr==0) {
      printf("SFFormat OK \n");
    } else {
      nErr = (int)SFGetLastError();
      printf("SFFormat Fail Err=%d \n", nErr); 
    } 
  }
  printf("\n");

close_disk:
  printf("press any key to close disk \n");
  fflush(stdout);
  getchar();
  nErr = SFDiskClose();

end_proc:
  printf("Exit FS_Sample \n");
  return nErr;  
}


//***************************
// 更新CDROM区
//---------------------
// 回调函数，返回更新进度
size_t SF_FUNC SFDiskUpdateCDROMCallBack(size_t nCustomData, size_t nPos, size_t nMax)
{
  if (nCustomData==1234) {
    if (nPos % 10 == 0) {
      printf("SFDiskUpdateCDROMCallBack: nCustomData=%llu, nPos=%d nMax=%d! \n", 
      #if defined( _WIN32 )
      (unsigned long long)((uint64_t)nCustomData), 
      #else
      (long long unsigned int)((uint64_t)nCustomData), 
      #endif
      (int)nPos, (int)nMax); 
    }
  }
  return 0;
}

#define FUNC_USE_ISO_FILE_HANDLE
#ifndef MAX_PATH
#define MAX_PATH 512
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((size_t)-1)
#endif

#define ERROR_CODE_FSUDISK_BASE  1000
//外壳库: 更新CDROM区 - 上一次任务正在执行（未完成），无法新建更新任务
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_RUNNING         (ERROR_CODE_FSUDISK_BASE + 124) 
//外壳库: 更新CDROM区 - ISO文件格式不正确
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_FORMAT_ERROR  (ERROR_CODE_FSUDISK_BASE + 125)
//外壳库: 更新CDROM区 - ISO文件太大(超出CDROM区容量) 
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_OVER_SIZE   (ERROR_CODE_FSUDISK_BASE + 126) 
//外壳库: 更新CDROM区 - ISO 文件拒绝访问
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ISO_ACCESS_DENY  (ERROR_CODE_FSUDISK_BASE + 127)
//外壳库: 更新CDROM区 - 出错（可能设备被断开） 
#define ERROR_CODE_FSSHELL_UPDATE_CDROM_ERROR          (ERROR_CODE_FSUDISK_BASE + 128) 
      

int DEV_UpdateCDROM(char* szDrive)
{
  int nRet;
  int nLastError;
  //size_t nPathDelim = 0;
#ifdef FUNC_USE_ISO_FILE_HANDLE
  size_t hISOFile;
  int hISOFile_C;
#endif

  char nOption;

  char sISOFile[MAX_PATH]={0};

  #ifdef _WIN32
  char* szISOFile;  
  #endif

// 1. 生成ISO文件路径
#ifdef _WIN32
  if (GetModuleFileNameA(0, sISOFile, MAX_PATH-1) == 0) {
    printf("GetModuleFileNameA FAIL, errno=%d \n", errno);
    return -1;
  }
  szISOFile = ChangeFileName(sISOFile, "SECZURE_TEST.iso");
  memset(&sISOFile[0], 0, MAX_PATH);
  strcat(&sISOFile[0], szISOFile);
  free(szISOFile);
#else
  if (getcwd((char*)&sISOFile[0], MAX_PATH-1)==NULL) {
    printf("getcwd FAIL, errno=%d \n", errno);
    return -1;
  }
  strcat(&sISOFile[0], "/SECZURE_TEST.iso");
#endif

  

  printf("\n- Do you want to update CDROM with ISO File: \n- %s . \n- press Enter to skip(Y or [N])\n", sISOFile);


  nOption = getInputOption();

  if (nOption=='Y' || nOption=='y') {

    // 2. 烧录ISO文件到光盘区(使用文件名模式, 注意文件名编码为UTF8)
    nRet = SFDiskUpdateCDROM(szDrive, &sISOFile[0], &SFDiskUpdateCDROMCallBack,1234);

    if (nRet==0) {
      printf("SFDiskUpdateCDROM: success ! \n"); 
    }
    else {
      nLastError = SFGetLastError();
      printf("SFDiskUpdateCDROM: Update CDROM With ISO file error! errorcode:%08x(%d), LastError:%08x(%d) \n", nRet, nRet, nLastError, nLastError); 
    }
  }

  return 0;
}

//******************************************************************
// 设备相关功能的示例

int DEV_Sample(void)
{
  int nErr=0;
  int nRetry;
  uint32_t nBusNum;
  uint32_t nDevAddr;

  char szDrive[4]={0, ':', 0, 0};
  char* szSerial;
  int nLen;
  int64_t nCapacity;
  int nIdx;
  //int nCnt;
  struct TFSLUNInfoList aLUNInfoList;
  
#ifdef _WIN32
  int nBufferLength = 64;
  char * szDrives = (char*)malloc(nBufferLength); 

  memset(szDrives, 0, nBufferLength);
  nBufferLength = SFDiskGetDrives(szDrives, nBufferLength);
  if (nBufferLength == 0) {
    printf("SFDiskGetDrives FAIL! \n");
    return 0;
  }
  // 取第一个盘符

  szDrive[0] = szDrives[0];

  free(szDrives);

#else
  //********************************************
  // 以下为 SDK API调用
  // 1. 在USB Driver Mode时，在调用过程中会卸载可见分区(光盘区和普通区<公开区，安全区等>)，无法再使用
  // 2. 20180930 - 在支持设置SCSI Driver Mode之后，光盘区 普通区不会被卸载
  // 3. SZU113型号设备可使用USB Driver Mode且不卸载可见分区
  //*****************
  szDrive[0] = 'A';
#endif

  // 获取 盘符对应的设备节点（BUSNUM DEVNUM）
  nErr = SFDiskGetConnectionAddress(szDrive, &nBusNum, &nDevAddr);
  printf("SFDiskGetConnectionAddress nErr=%d nBusNum=%03d nDevAddr=%03d \n", nErr, nBusNum, nDevAddr);
  // re-try(maybe: wait for usb-fs instance ready or mount done)
  nRetry = 10;
  while (nErr!=0) {
#ifdef _WIN32
    Sleep(1000);
#else
    usleep(1000*1000*1); //wait 1 sec
#endif
    nErr = SFDiskGetConnectionAddress(szDrive, &nBusNum, &nDevAddr);
    printf("SFDiskGetConnectionAddress nErr=%d nBusNum=%03d nDevAddr=%03d \n", nErr, nBusNum, nDevAddr); 
    nRetry--;
    if (nRetry<=0)
      break;
  }

  if (nErr!=0) 
    goto end_proc; 
  
  //OPEN DISK // for DEV_UpdateCDROM(WRITE: CDROM, DEV PROP, ...)
  nErr = SFDiskOpen(szDrive, "123456"); printf("SFDiskOpen=%d \n", nErr); 
  // re-try(maybe: wait for usb-fs instance ready or mount done)
  nRetry = 10;
  while (nErr!=0) {
#ifdef _WIN32
    Sleep(1000);
#else
    usleep(1000*1000*1); //wait 1 sec
#endif
    nErr = SFDiskOpen(szDrive/*"A:"*/, "123456"); printf("SFDiskOpen=%d nRetry=%d\n", nErr, nRetry); 
    nRetry--;
    if (nRetry<=0)
      break;
  }

  if (nErr!=0) 
    goto end_proc;  
  
  //**********************************
  // Get Device SN 
  nLen = 128;
  szSerial = (char*)malloc(nLen); memset(szSerial, 0, nLen);
  nLen = SFDiskGetSN(szDrive, szSerial, nLen);
  if (nLen<=0) {
    printf("SFDiskGetSN FAIL \n"); 
    free(szSerial);
    szSerial = NULL;

    goto close_disk;
  }
  
  printf("SFDiskGetSN: %s \n", szSerial);   
  free(szSerial);

  //**********************************
  // Get Device Capacity
  nCapacity = 0;
  nErr = SFDiskGetCapacity(szDrive, &nCapacity); 
  
  printf("SFDiskGetCapacity=%d capacity=%lld ( %llu MB)\n", nErr, 
    (long long int)nCapacity, 
    (long long unsigned int)((uint64_t)nCapacity/(1024*1024))); 
  if (nErr!=0) 
    goto close_disk;

  // 更新光盘区
  DEV_UpdateCDROM(szDrive);

  //**********************************
  // Get Device LUN Information    
  memset(&aLUNInfoList, 0, sizeof(struct TFSLUNInfoList));
  nErr = SFDiskGetLUNInfoList(szDrive, &aLUNInfoList);printf("SFDiskGetLUNInfoList=%d \n", nErr); 
  if (nErr!=0) 
    goto close_disk;    
  for (nIdx=0; nIdx<8; nIdx++) {
    if (aLUNInfoList.m_List[nIdx].m_Type==0) //结束项
      break;
      
    printf("LUNInfoList.%d :  \n  m_DevLUN=%d \n  m_Type=%d \n  m_PermReadOnly=%d \n  m_TempReadOnly=%d \n  m_Size=%llu (%llu MB) \n", 
      nIdx, 
      aLUNInfoList.m_List[nIdx].m_DevLUN, 
      aLUNInfoList.m_List[nIdx].m_Type, 
      aLUNInfoList.m_List[nIdx].m_PermReadOnly, 
      aLUNInfoList.m_List[nIdx].m_TempReadOnly, 
      (long long unsigned int)aLUNInfoList.m_List[nIdx].m_Size, 
      (long long unsigned int)((uint64_t)aLUNInfoList.m_List[nIdx].m_Size/(1024*1024)));
  }
    
    
  printf("\n");
  
close_disk:
  printf("press any key to close disk \n");
  fflush(stdout);
  getchar();
  nErr = SFDiskClose();     
  

end_proc:
  printf("Exit DEV_Sample \n");
  return nErr;  
}


#if defined (__ANDROID__) || defined( __linux )
//******************************************************************
// OS系统 MOUNT相关功能的示例
void OS_Sample(void)
{
  //int nErr;
  int   i;
  int   nIdx;
  int   nMntCnt;
  int   nConnCnt;
  struct disk_connect_info_list disk_conn_info_list;
  struct disk_mount_info_list a_mount_list;

  //**********************************************
  // 可见分区[光盘区 普通区(公开区，安全区...)]挂载信息
  //***************
  // 获取可见分区[光盘区（CDROM区）或普通区]的挂载路径， 
  // 说明：在USB Driver Mode时，由于U盘通过SDK访问时会使用自带的USB驱动代替系统的USB驱动，
  // 导致系统中已挂载的可见分区(光盘区和普通区)被自动卸载，因此不符合以下使用规则会无法获取挂载路径：
  // 1) 必须在未SFDiskOpen前（或SFDiskClose之后，此时需等待系统完成重新挂载）
  // 2) 不能调用 SFDiskGetDrives，SFDiskGetSN等, 会自动卸载可见分区(光盘区和普通区)
  // 3) 20180930 - 在支持设置SCSI Driver Mode之后，可见分区(光盘区和普通区)不会被卸载
  // 4) SZU113型号设备可使用USB Driver Mode且不卸载可见分区
  
  // call SFGetDiskConnectionList() in fsshell_helper.c 
  //nConnCnt = SFGetDiskConnectionListByID(0xF118, 0, &disk_conn_info_list);
  nConnCnt = SFGetDiskConnectionList(&disk_conn_info_list);
  printf("SFGetDiskConnectionList: nConnCnt=%d \n", nConnCnt);

  if (nConnCnt>0) 
  {    
    for (i=0;i<128;i++) 
    {
      if (i>=nConnCnt)
        break;
      if (disk_conn_info_list.m_list[i].busnum<0)
        break;

      nMntCnt = SFGetDiskMountInfoByConnection(
        (unsigned int)disk_conn_info_list.m_list[i].busnum, 
        (unsigned int)disk_conn_info_list.m_list[i].devnum, 
        &a_mount_list);
      printf("SHGetDiskMountInfo: nMntCnt=%d \n", nMntCnt); 
      if (nMntCnt>0)
      for (nIdx=0; nIdx<nMntCnt; nIdx++) {
        if (a_mount_list.m_list[nIdx].m_Type==0) 
          break;
        printf("MountInfo[%d]: m_SysLUN=%d, m_Type=%d m_blk_path=%s, m_fs_Path=%s\n", 
          nIdx, 
          a_mount_list.m_list[nIdx].m_SysLUN, a_mount_list.m_list[nIdx].m_Type,
          a_mount_list.m_list[nIdx].m_blk_path, a_mount_list.m_list[nIdx].m_fs_Path
          ); 
      }
    }    
  }
  return ;
}
#endif

#if defined( __linux )
int is_os_fedora(int nMajor, int nMinor)
{
  char *filename = "/etc/issue"; 
  FILE * F;
  char buffer[256]={0};
  char item[64]={0};
  int  i_begin=0;
  int  i_cur=0;
  int  n_tmp=0;
  
  F=fopen(filename,"rb");
  if (!F)
    return 0;
  fgets(buffer, sizeof(buffer), F);
  fclose(F);
  
  
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      break;
    }
    i_cur++;
  }
  if (strcmp("Fedora", item)) {
    return 0;
  }
  
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]==' ') 
      break;
    i_cur++;
  }
  
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]=='.') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMajor)
    return 0;
    
  if (n_tmp>nMajor)
    return 1;
      
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMinor)
    return 0;
  return 1;
}


int is_os_redhat(int nMajor, int nMinor)
{
  char *filename = "/etc/issue"; 
  FILE * F;
  char buffer[256]={0};
  char item[64]={0};
  int  i_begin=0;
  int  i_cur=0;
  int  n_tmp=0;
  
  F=fopen(filename,"rb");
  if (!F)
    return 0;
  fgets(buffer, sizeof(buffer), F);
  fclose(F);
  
  
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      break;
    }
    i_cur++;
  }
  if (strcmp("Red", item)) {
    return 0;
  }
  
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      break;
    }
    i_cur++;
  }
  if (strcmp("Hat", item)) {
    return 0;
  }  
  
  while (1) {
    i_cur++;
    i_begin = i_cur;
    while (i_cur<256) {
      if (buffer[i_cur]==' ') {
        buffer[i_cur] = 0x00;
        strcpy(item, &buffer[i_begin]);
        break;
      }
      i_cur++;
    }
    if (strcmp("Release", item)==0) {
      break;
    }
    if (strcmp("release", item)==0) {
      break;
    }    
    
    if (i_cur>=256)
      return 0;
  }
  
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]=='.') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMajor)
    return 0;
    
  if (n_tmp>nMajor)
    return 1;
      
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMinor)
    return 0;
  return 1;
}


int is_os_centos(int nMajor, int nMinor)
{
  char *filename = "/etc/issue"; 
  FILE * F;
  char buffer[256]={0};
  char item[64]={0};
  int  i_begin=0;
  int  i_cur=0;
  int  n_tmp=0;
  
  F=fopen(filename,"rb");
  if (!F)
    return 0;
  fgets(buffer, sizeof(buffer), F);
  fclose(F);
  
  
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      break;
    }
    i_cur++;
  }
  if (strcmp("CentOS", item)) {
    return 0;
  }
  
  while (1) {
    i_cur++;
    i_begin = i_cur;
    while (i_cur<256) {
      if (buffer[i_cur]==' ') {
        buffer[i_cur] = 0x00;
        strcpy(item, &buffer[i_begin]);
        break;
      }
      i_cur++;
    }
    if (strcmp("Release", item)==0) {
      break;
    }
    if (strcmp("release", item)==0) {
      break;
    }    
    
    if (i_cur>=256)
      return 0;
  }
  
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]=='.') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMajor)
    return 0;
    
  if (n_tmp>nMajor)
    return 1;
      
  i_cur++;
  i_begin = i_cur;
  while (i_cur<256) {
    if (buffer[i_cur]==' ') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item);
  if (n_tmp<nMinor)
    return 0;
  return 1;
}


int is_os_ubuntu(int nMajor, int nMinor)
{
/*
ID=ubuntu
VERSION_ID="16.04"
*/

  char *filename = "/etc/os-release"; 
  FILE * F;
  char buffer[512]={0};
  char item[64]={0};
  char item2[64]={0};
  int  i_begin=0;
  int  i_cur=0;
  int  n_tmp=0;
  
  F=fopen(filename,"rb");
  if (!F)
    return 0;
  while (true) {
    if (fgets(&buffer[i_cur], sizeof(buffer)-i_cur, F)==NULL) 
      break;
    n_tmp = strlen(&buffer[i_cur]);
    i_cur = i_cur + n_tmp;
  }
  fclose(F);

  i_cur = 0;
  while (i_cur<512) {
    if (buffer[i_cur]=='=') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      //printf("is_os_ubuntu: %s \n", item);
      if (!strcmp("ID", item)) {
        i_cur++;
        break;
      }

    } else if ((buffer[i_cur]=='\n')) {
      buffer[i_cur] = 0x00;
      i_begin = i_cur+1;
      //printf("is_os_ubuntu: next line i_cur= %d \n", i_cur);
    } else if ((buffer[i_cur]=='\r')) {
      buffer[i_cur] = 0x00;
      i_begin = i_cur+1;
      //printf("is_os_ubuntu: return i_cur= %d \n", i_cur);
    }
    i_cur++;
  }
  
  if (i_cur==512)
    return 0;
    
  i_begin = i_cur;
  while (i_cur<512) {
    if (buffer[i_cur]=='\n' || buffer[i_cur]=='\r') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      if (!strcmp("ubuntu", item)) {
        i_cur++;
        if (buffer[i_cur]=='\n' || buffer[i_cur]=='\r') {
          buffer[i_cur] = 0x00;
          i_cur++;
        }
        break;
      } else {
        return 0;
      }     
    }
    i_cur++;
  }
  
  i_begin = i_cur;
  while (i_cur<512) {
    if (buffer[i_cur]=='=') {
      buffer[i_cur] = 0x00;
      strcpy(item, &buffer[i_begin]);
      if (!strcmp("VERSION_ID", item)) {
        i_cur++;
        break;
      }      
    } else if ((buffer[i_cur]=='\n')) {
      buffer[i_cur] = 0x00;
      i_begin = i_cur+1;
    } else if ((buffer[i_cur]=='\r')) {
      buffer[i_cur] = 0x00;
      i_begin = i_cur+1;
    }
    i_cur++;
  }
  if (i_cur==512)
    return 0;
    
  i_begin = i_cur;
  while (i_cur<512) {
    if (buffer[i_cur]=='\n' || buffer[i_cur]=='\r') {
      buffer[i_cur] = 0x00;
      break;
    }
    i_cur++;
  }    
  
  memset(item, 0, 64);
  strcpy(item, &buffer[i_begin]);
  
  i_begin = 0;
  i_cur=0;
  while (i_cur<64) {
    if (item[i_cur]=='\"') {
      buffer[i_cur] = 0x00;
      i_cur++;
      i_begin = i_cur;
    }
    else if (item[i_cur]=='.') {
      buffer[i_cur] = 0x00;
      strcpy(item2, &item[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item2);
  if (n_tmp<nMajor)
    return 0;
    
  if (n_tmp>nMajor)
    return 1;
    
  i_cur++;
  i_begin = i_cur;
  while (i_cur<64) {
    if (buffer[i_cur]==' ' || buffer[i_cur]=='\"' || buffer[i_cur]=='\n'
        || buffer[i_cur]=='\r') {
      buffer[i_cur] = 0x00;
      strcpy(item2, &item[i_begin]);    
      break;
    }
    i_cur++;
  }  
  n_tmp = atoi(item2);
  if (n_tmp<nMinor)
    return 0;
  return 1;  
}
#endif


// 20230420 使用DRIVER_USB_SCSI驱动，访问sg设备，在访问CDROM光盘区时，不需要ROOT权限，而公开区和安全区(DISK类型)时仍然则需要ROOT权限
#define FUNC_SUPPORT_SCSI_GENERIC 1

// 获取推荐的驱动模式
// linux上 驱动模式说明:
// 0 - DERVER_USB 使用libusb.so代替系统驱动，使用过程中将卸载分区(SZU313设备不会卸载分区)
// 1 - DERVER_USB_SCSI 使用系统SCSI驱动模式，使用过程中支持挂载分区，但因部分系统不支持转发特殊指令(如redhat5.5)，兼容性较差
uint32_t GetRecommendDriverMode()
{
  uint32_t nMode = DRIVER_USB;
  
  #if defined( __ANDROID__ )
  nMode = DRIVER_USB; // ANDROID OS : ndk-dev only support [usb driver mode]
  #endif
    
  #if defined( __linux )

  #if FUNC_SUPPORT_SCSI_GENERIC
  nMode = DRIVER_USB_SCSI; 
  // TODO 实测 CentOS6.3 不支持SCSI驱动模式
  // 问题: 底层部分指令会失败，传输短数据（如64字节，512字节内）则可以成功；读写指令传输大数据则失败，出现内存访问异常，sg设备驱动版本较低导致？)，
  // 这里限制6.9版本后才使用SCSI驱动模式
  if (is_os_centos(0,0)) {
    if (is_os_redhat(6, 9)) {
      //printf("red hat 6.0-x.x \n"); 
      //nMode = DRIVER_USB;      
    }
    else {
      printf("centos 0.0-6.8 \n"); 
      nMode = DRIVER_USB;
    }
  }  
  #else
  // !!! linux 有些版本SCSI驱动不支持转发私有USB指令，只能使用libusb驱动模式
  if (is_os_fedora(0,0)) {
    if (is_os_fedora(11,0)) { //fedora 11 之后版本使用usb driver mode
      nMode = DRIVER_USB;
    }else {
      nMode = DRIVER_USB_SCSI; // set [scsi driver mode] for compatibility
    }
  } else if (is_os_redhat(0,0)) {
    if (is_os_redhat(6, 0)) {
      //printf("red hat 6.0-x.x \n"); 
      nMode = DRIVER_USB;      
    }
    else {
      printf("red hat 0.0-5.x \n"); 
      nMode = DRIVER_USB;
    }
  } else if (is_os_centos(0,0)) {
    if (is_os_redhat(6, 9)) {
      //printf("red hat 6.0-x.x \n"); 
      //nMode = DRIVER_USB;      
    }
    else {
      printf("centos 0.0-6.8 \n"); 
      nMode = DRIVER_USB;
    }
  } else if (is_os_ubuntu(0, 0)) {
    if (is_os_ubuntu(16, 0)) {
      printf("ubuntu 16.0-x.x \n");
      nMode = DRIVER_USB_SCSI;
    } else {
      printf("ubuntu 0.0-13.x \n");
      nMode = DRIVER_USB;
    }
    
  } else {
    printf("other linux \n"); 
	  nMode = DRIVER_USB;
  }
  #endif
  #endif
  
  #ifdef _WIN32
  nMode = DRIVER_USB_SCSI;
  #endif
  
  return nMode;
}

void fsshell_demo(void)
{
  int nUSBCnt;
  char nOption;
  
	#ifdef _WIN32
  UINT32 nOldErrorMode;
  #endif
  UINT32 nDriverMode;
    
  #if defined( _WIN32 )
  printf("FSShell Win32 C Demo V 1.1 \n"); 
  #else
  printf("FSShell Linux C Demo V 1.1 \n"); 
  #endif
  
  #ifdef _WIN32
	// Disable Windows OS Runtime Error
	nOldErrorMode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
  #endif
    
  #ifdef __MUSL__
  SFInitMuslSystem();
  #endif

	
#if FUNC_SUPPORT_SCSI_GENERIC
	// 默认驱动模式处理
	nDriverMode = GetRecommendDriverMode();	
#else
	// 20230414 SZU113C-复合设备型内部可以使用 DRIVER_USB 模式，若无需兼容旧型号SZU113设备，可使用下面这一行，删除默认驱动模式处理代码
	#if FUNC_USE_SZU313_Composite_Only	
	nDriverMode = DRIVER_USB;
	#else
	nDriverMode = GetRecommendDriverMode();	
	#endif
#endif
  SFDiskSetDriverMode(nDriverMode); // set [usb driver mode] 
  printf("SFDiskSetDriverMode nDriverMode=%d \r\n", nDriverMode);
  
  
  while (1) {
    printf("enum devices... \n");
    //nUSBCnt = SFDiskGetCountByID(0x1009, 0); // 传入USB设备的VID PID来获取设备数量
    //nUSBCnt = SFDiskGetCountByID(0xF118, 0); 
    // !!!!!!!!!!!!
    //注意: 同时指定VID和PID时，SDK内部(所有操作)将会先过滤掉ID不匹配的设备，此时可避免SDK使用过程中对第三方普通U盘的影响(如普通U盘分区突然被卸载)
    //nUSBCnt = SFDiskGetCountByID(0xF118, 0x113C);
    nUSBCnt = SFDiskGetCount(); // 内部按照数组科技U盘的VID获取设备数量

    if (nUSBCnt==0) {
      printf("NO USB Device, please insert a USB Device and restart demo \n");
      printf("press any key to Exit demo \n");
    fflush(stdout);
      getchar();
      goto end_proc;
    }
    
    
    printf("%d USB Device Found, press an [Option] number key(1 ~ 2) and ENTER to continue \n", nUSBCnt);
    printf(" 1 -> FSShell File System process sample\n");
    printf(" 2 -> FSShell Device Function process sample\n");
    printf(" 3 -> OS disk mount INFO function sample\n");
    printf(" another key to exit\n");
    
    nOption = getInputOption(); 
    
    if (nOption=='1')
      /* return */ FS_Sample();
    else if (nOption=='2')
      /* return */ DEV_Sample();  
  #if defined (__ANDROID__) || defined( __linux )
    else if (nOption=='3')
      /* return */ OS_Sample();  
  #endif
    else
      break;
  }  
end_proc:
  printf("Exit Demo \n");

  return ;
}

#ifdef _MSC_VER
#else
#if defined( __linux ) 
int main(void)
{
    const char *exe = self_exe();
    init_i18n(LOCALEDIR);
  fsshell_demo();
  return 1;
}
#endif
#endif

