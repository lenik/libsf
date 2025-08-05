#ifndef FS_SHELL_C_H
#define FS_SHELL_C_H

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "fsshellc_lib.h"


#ifndef O_DIRECTORY
//注意， 可能在arm中usr/include 的 fcntl.h 中没定义该常量，则需要根据自己的系统源码定义该常量
//#define O_DIRECTORY 040000
#define O_DIRECTORY 00200000
#endif

/* Macros for access() */
#ifndef R_OK
#define R_OK  4  /* Read */
#endif
#ifndef W_OK
#define W_OK  2  /* Write */
#endif
#ifndef X_OK
#define X_OK  1  /* Execute */
#endif
#ifndef F_OK
#define F_OK  0  /* Existence */
#endif

#if (_FILE_OFFSET_BITS==64)
#ifndef __USE_FILE_OFFSET64 
#define __USE_FILE_OFFSET64
#endif
#endif

#ifdef _LARGEFILE64_SOURCE
#ifndef __USE_LARGEFILE64
#define __USE_LARGEFILE64
#endif
#endif


#ifndef __USE_LARGEFILE64
typedef int64_t off64_t;
#endif

#if defined( _WIN32 )
#ifdef _MSC_VER
#define __FS_HAS_LARGE_FILE_STAT 1
#endif
#else
#ifndef __USE_FILE_OFFSET64 
#define __FS_HAS_LARGE_FILE_STAT 0
#else
#define __FS_HAS_LARGE_FILE_STAT 1
#endif
#endif

#if __FS_HAS_LARGE_FILE_STAT
// MSVC 没有定义stat64，而是用_stat64或__stat64，这里补充
#ifdef _MSC_VER
#define stat64 __stat64
#endif
#endif


//typedef ssize_t fsfd;


#if defined( _WIN32 )

//VS中存在部分未定义在这里补充
#ifdef _MSC_VER

// 截至VS2015仍需要下面补充
//#if (_MSC_VER<=1900)
//#define PATH_MAX  260
#ifndef _MODE_T_
#define _MODE_T_
typedef unsigned int mode_t;
#endif
//#endif

#endif

// win32 下 若没有定义 dirent.h，则在这里增加定义
#ifndef __FS_HAS_DIRENT_H

/*-------------dirent.h----------------------*/

/* Indicates that d_type field is available in dirent structure */
#define _DIRENT_HAVE_D_TYPE

/* Indicates that d_namlen field is available in dirent structure */
#define _DIRENT_HAVE_D_NAMLEN

/* Entries missing from MSVC 6.0 */
#if !defined(FILE_ATTRIBUTE_DEVICE)
#   define FILE_ATTRIBUTE_DEVICE 0x40
#endif

/* File type and permission flags for stat(), general mask */
#if !defined(S_IFMT)
#   define S_IFMT _S_IFMT
#endif

/* Directory bit */
#if !defined(S_IFDIR)
#   define S_IFDIR _S_IFDIR
#endif

/* Character device bit */
#if !defined(S_IFCHR)
#   define S_IFCHR _S_IFCHR
#endif

/* Pipe bit */
#if !defined(S_IFFIFO)
#   define S_IFFIFO _S_IFFIFO
#endif

/* Regular file bit */
#if !defined(S_IFREG)
#   define S_IFREG _S_IFREG
#endif

/* Read permission */
#if !defined(S_IREAD)
#   define S_IREAD _S_IREAD
#endif

/* Write permission */
#if !defined(S_IWRITE)
#   define S_IWRITE _S_IWRITE
#endif

/* Execute permission */
#if !defined(S_IEXEC)
#   define S_IEXEC _S_IEXEC
#endif

/* Pipe */
#if !defined(S_IFIFO)
#   define S_IFIFO _S_IFIFO
#endif

/* Block device */
#if !defined(S_IFBLK)
#   define S_IFBLK 0
#endif

/* Link */
#if !defined(S_IFLNK)
#   define S_IFLNK 0
#endif

/* Socket */
#if !defined(S_IFSOCK)
#   define S_IFSOCK 0
#endif

/* Read user permission */
#if !defined(S_IRUSR)
#   define S_IRUSR S_IREAD
#endif

/* Write user permission */
#if !defined(S_IWUSR)
#   define S_IWUSR S_IWRITE
#endif

/* Execute user permission */
#if !defined(S_IXUSR)
#   define S_IXUSR 0
#endif

/* Read group permission */
#if !defined(S_IRGRP)
#   define S_IRGRP 0
#endif

/* Write group permission */
#if !defined(S_IWGRP)
#   define S_IWGRP 0
#endif

/* Execute group permission */
#if !defined(S_IXGRP)
#   define S_IXGRP 0
#endif

/* Read others permission */
#if !defined(S_IROTH)
#   define S_IROTH 0
#endif

/* Write others permission */
#if !defined(S_IWOTH)
#   define S_IWOTH 0
#endif

/* Execute others permission */
#if !defined(S_IXOTH)
#   define S_IXOTH 0
#endif

/* Maximum length of file name */
#if !defined(PATH_MAX)
#   define PATH_MAX MAX_PATH
#endif
#if !defined(FILENAME_MAX)
#   define FILENAME_MAX MAX_PATH
#endif
#if !defined(NAME_MAX)
#   define NAME_MAX FILENAME_MAX
#endif

/* File type flags for d_type */
#define DT_UNKNOWN 0
#define DT_REG S_IFREG
#define DT_DIR S_IFDIR
#define DT_FIFO S_IFIFO
#define DT_SOCK S_IFSOCK
#define DT_CHR S_IFCHR
#define DT_BLK S_IFBLK
#define DT_LNK S_IFLNK

/* Macros for converting between st_mode and d_type */
#define IFTODT(mode) ((mode) & S_IFMT)
#define DTTOIF(type) (type)

/*
 * File type macros.  Note that block devices, sockets and links cannot be
 * distinguished on Windows and the macros S_ISBLK, S_ISSOCK and S_ISLNK are
 * only defined for compatibility.  These macros should always return false
 * on Windows.
 */
#if !defined(S_ISFIFO)
#   define S_ISFIFO(mode) (((mode) & S_IFMT) == S_IFIFO)
#endif
#if !defined(S_ISDIR)
#   define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
#endif
#if !defined(S_ISREG)
#   define S_ISREG(mode) (((mode) & S_IFMT) == S_IFREG)
#endif
#if !defined(S_ISLNK)
#   define S_ISLNK(mode) (((mode) & S_IFMT) == S_IFLNK)
#endif
#if !defined(S_ISSOCK)
#   define S_ISSOCK(mode) (((mode) & S_IFMT) == S_IFSOCK)
#endif
#if !defined(S_ISCHR)
#   define S_ISCHR(mode) (((mode) & S_IFMT) == S_IFCHR)
#endif
#if !defined(S_ISBLK)
#   define S_ISBLK(mode) (((mode) & S_IFMT) == S_IFBLK)
#endif

/* Return the exact length of the file name without zero terminator */
#define _D_EXACT_NAMLEN(p) ((p)->d_namlen)

/* Return the maximum size of a file name */
#define _D_ALLOC_NAMLEN(p) ((PATH_MAX)+1)



#ifdef __cplusplus
extern "C" {
#endif


  /* Wide-character version */
  struct _wdirent {
      /* Always zero */
      long d_ino;

      /* File position within stream */
      long d_off;

      /* Structure size */
      unsigned short d_reclen;

      /* Length of name without \0 */
      size_t d_namlen;

      /* File type */
      int d_type;

      /* File name */
      wchar_t d_name[PATH_MAX+1];
  };
  typedef struct _wdirent _wdirent;

  struct _WDIR {
      /* Current directory entry */
      struct _wdirent ent;

      /* Private file data */
      WIN32_FIND_DATAW data;

      /* True if data is valid */
      int cached;

      /* Win32 search handle */
      HANDLE handle;

      /* Initial directory name */
      wchar_t *patt;
  };
  typedef struct _WDIR _WDIR;

  /* Multi-byte character version */
  struct dirent {
      /* Always zero */
      long d_ino;

      /* File position within stream */
      long d_off;

      /* Structure size */
      unsigned short d_reclen;

      /* Length of name without \0 */
      size_t d_namlen;

      /* File type */
      int d_type;

      /* File name */
      char d_name[PATH_MAX+1];
  };
  typedef struct dirent dirent;

  struct DIR {
      struct dirent ent;
      struct _WDIR *wdirp;
  };
  typedef struct DIR DIR;
#ifdef __cplusplus
}
#endif

#endif
#endif

#if !defined(NAME_MAX)
#   define NAME_MAX 1024
#endif

#ifdef __cplusplus
extern "C" {
#endif

//************************ simulate linux file-api **************************
extern int fsshell_creat(const char *filename, ...);
extern int fsshell_creat2(const char *filename, mode_t mode);
extern int fsshell_open(const char *pathname, int flags, ...); 
extern int fsshell_open2(const char *pathname, int flags, mode_t mode);
extern int fsshell_close(int fd);
extern ssize_t fsshell_read(int fd,void *buf,size_t nbytes);
extern ssize_t fsshell_write(int fd, const void *buf, size_t nbytes);
extern off_t fsshell_lseek(int fd,off_t offset,int whence);
extern off64_t fsshell_lseek64(int fd, off64_t offset,int whence);
extern int fsshell_fsync(int fd);
extern int fsshell_access (const char *name, int mode);
extern int fsshell_stat(char *pathname,struct stat *buf);
extern int fsshell_fstat(int fd,struct stat *buf);
extern int fsshell_lstat(char *pathname,struct stat *buf);
// #if __FS_HAS_LARGE_FILE_STAT
// extern int fsshell_stat64(char* pathname, struct stat64 *buf);
// extern int fsshell_fstat64(int fd, struct stat64 *buf);
// extern int fsshell_lstat64(char* pathname, struct stat64 *buf);
// #endif
extern int fsshell_truncate(const char *pathname, off_t length) ; 
extern int fsshell_ftruncate(int filedes, off_t length) ;
extern int fsshell_truncate64(const char* pathname, off64_t length);
extern int fsshell_ftruncate64(int filedes, off64_t length);
extern int fsshell_rename(const char *oldname, const char *newwname) ;

//int fchmod(int fd, mode_t mode);
//int chown(const char *pathname,uid_t owner,gid_t group);
//int fchown(int fd, uid_t owner, gid_t group);
//int lchown(const char *pathname, uid_t owner, gid_t group);
//int link(const char *oldpath, const char *newpath) ;
extern int fsshell_unlink(const char *pathname) ;
//int symlink(const char *oldpath, const char *sympath) ;
//int readlink(const char *pathname, char *buf, int bufsize) ;
//#include <utime.h>
//int utime (const char *name, const struct utimebuf *t);
extern int fsshell_remove(const char *pathname) ;

// int ioctl(int d, int request,...);
// int fcntl(int fd, int cmd);
// int fcntl(int fd, int cmd, long arg);
// int fcntl(int fd,int cmd, struct flock *lock);
// void * fsshell_mmap(void *start,size_t length,int prot,int flags,int fd,off_t offsize);

//**********************************directory api**********************
extern int fsshell_mkdir(const char *pathname, mode_t mode);
extern int fsshell_rmdir(const char *pathname);

#define FS_DIR_MAX_PATH 512

struct FS_DIR_ENT_STRUCT 
{
  struct dirent d_ent;
  void* m_next;
};

#define FS_DIR_ENT struct FS_DIR_ENT_STRUCT

struct FS_DIR_STRUCT
{
  char	name[FS_DIR_MAX_PATH];
  int	error;
  off_t	offset;
  char*	files;
  FS_DIR_ENT* m_first;
  FS_DIR_ENT* m_last;
};

#define FS_DIR struct FS_DIR_STRUCT

extern FS_DIR * fsshell_opendir(const char *pathname) ;
extern struct dirent * fsshell_readdir(FS_DIR *dir);
extern void fsshell_rewinddir(FS_DIR *dir);
extern void fsshell_seekdir(FS_DIR * dir,off_t offset);
extern off_t fsshell_telldir(FS_DIR *dir);
extern int fsshell_closedir(FS_DIR *dir); 

//************************ simulate C file-api **************************
#define FS_FILE_MAX_PATH 512

struct FS_FILE_STRUCT
{
  char	name[FS_FILE_MAX_PATH];
  int	fd;
  int	error;
  int	buffer_need_write;
  int	buffer_len; // length of buffer_data
  int	buffer_pos; // file pointer inside buffer_data
  char*	buffer_data;
};

#define FS_FILE struct FS_FILE_STRUCT

extern FS_FILE * fsshell_fopen(const char *path, const char *mode);
extern FS_FILE * fsshell_fdopen(int fd,const char * mode);
extern FS_FILE * fsshell_freopen(const char * path,const char * mode,FS_FILE * stream);
extern int fsshell_fgetc(FS_FILE *stream);
extern int fsshell_fputc(int c, FS_FILE *stream);
extern char* fsshell_fgets(char *s, int n, FS_FILE *stream);
extern int fsshell_fputs(const char *s, FS_FILE *stream);
extern int fsshell_fprintf(FS_FILE *stream, const char *format, ...);
//extern int fsshell_fscanf (FS_FILE *stream, const char *format, ...);
extern size_t fsshell_fread(void *ptr, size_t size, size_t n, FS_FILE *stream);
extern size_t fsshell_fwrite (const void *ptr, size_t size, size_t n, FS_FILE *stream);
extern int fsshell_feof(FS_FILE * stream);
extern int fsshell_ferror(FS_FILE * stream);
extern int fsshell_fgetpos(FS_FILE *stream, fpos_t *pos);
extern int fsshell_fsetpos(FS_FILE *stream, const fpos_t *pos);
extern int fsshell_fseek(FS_FILE *stream, long offset, int whence); 
extern int fsshell_fseek64(FS_FILE* stream, long long offset, int whence);
extern long fsshell_ftell(FS_FILE * stream);
extern long long fsshell_ftell64(FS_FILE* stream);
extern void fsshell_rewind(FS_FILE * stream);
extern int fsshell_fflush(FS_FILE *stream);
extern int fsshell_fclose (FS_FILE *stream);

extern int fsshell_fileno(FS_FILE * stream);
extern int fsshell_getc(FS_FILE * stream);
extern int fsshell_putc(int c,FS_FILE * stream);
extern void fsshell_clearerr(FS_FILE * stream);

#ifdef __cplusplus
}
#endif

#endif
