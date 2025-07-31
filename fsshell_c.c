#ifdef _MSC_VER
#pragma warning(once:4996)
#endif

#include <string.h> 
#include <stdarg.h>
#include <errno.h>

//#if defined (__ANDROID__) || defined( __linux )
#include "fsshell_helper.h"
//#endif
#include "fsshell_c.h"


//************************ simulate linux fs-api **************************

int fsshell_creat(const char *filename, ...)
{
  return fsshell_creat2(filename, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH);
}

int fsshell_creat2(const char *filename, mode_t mode)
{
  int fd;
  
  fd = SFCreate(filename); // 1-> if file not exist: create  2-> if file exists: open and truncate size to 0
  if (IsValidfd(fd)) {
    // SUCCESSFUL
    //printf("fsshell_creat2 ok"); 
  } else {
    //printf("fsshell_creat2 fail"); 
    errno = EACCES;
    fd = -1;
  }

//func_end:
  return fd;
}

int fsshell_open(const char *pathname, int flags, ...)
{
  return fsshell_open2(pathname, flags, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH);
}

int fsshell_open2(const char *pathname, int flags, mode_t mode)
{
  int fd;
  uint32_t fattr;
  int64_t nSize;
  
  fattr = SFGetAttrEx(pathname);

  // only care parameter-mode while O_CREAT in flags
  if ((flags & O_CREAT) == O_CREAT) {
    // create or truncate size to 0
    if ((flags & O_TRUNC) == O_TRUNC) {
      return fsshell_creat(pathname, mode);
    }

    // fail if exists
    if ((flags & O_EXCL) == O_EXCL) { 
      if (fattr!=FILE_ATTR_INVALID) {
        errno = EEXIST;
        fd = -1;
        goto func_end;
      }
    }
  }
  else if ((flags & O_DIRECTORY) == O_DIRECTORY) {
    //fattr = SFGetAttrEx(pathname);
    if (!IsDirectoryAttribute(fattr)) {
        errno = ENOTDIR;
        fd = -1;
        goto func_end;
    }
  }

  if (IsDirectoryAttribute(fattr)) {
      errno = EACCES;
      fd = -1;
      goto func_end;
  }

  // open file
  if ((flags & O_RDONLY) == O_RDONLY)  
    fd = SFOpenReadOnly(pathname);
  else
    fd = SFOpen(pathname); 

  if (IsValidfd(fd)) {
    // SUCCESSFUL
    if ((flags & O_APPEND) == O_APPEND) { // seek to end
      nSize = SFGetSize(fd); 
      if (nSize>0)
        SFSeek(fd, (ssize_t)nSize, SEEK_SET);
    }
  } else {
    if ((flags & O_CREAT) == O_CREAT) {
      if (fattr==FILE_ATTR_INVALID) { //not exists, then create
        return fsshell_creat(pathname, mode);
      }
    }
    errno = EACCES;
    fd = -1;
  }

func_end:
  return fd;
}

int fsshell_close(int fd)
{
  int nRet = SFClose(fd);
  if (nRet<0) {
    errno = EINVAL;
  }
  return nRet;
}

ssize_t fsshell_read(int fd,void *buf,size_t nbytes)
{
  size_t nRet = (size_t)SFRead(fd, buf, (uint32_t)nbytes);
  if ((ssize_t)nRet < 0) {
    errno = EINTR;
  }
  return (ssize_t)nRet;
}

ssize_t fsshell_write(int fd, const void *buf, size_t nbytes)
{
  size_t nRet = (size_t)SFWrite(fd, (uint8_t *)buf, (uint32_t)nbytes);
  if ((ssize_t)nRet < 0) {
    errno = EINTR;
  }
  return (ssize_t)nRet;
}

off_t fsshell_lseek(int fd,off_t offset,int whence)
{
  return (off_t)SFSeek64(fd, (int64_t)offset, whence);
}

off64_t fsshell_lseek64(int fd,off64_t offset,int whence)
{
  return (off64_t)SFSeek64(fd, (off64_t)offset, whence);
}

int fsshell_fsync(int fd)
{
  return 0;
}

int fsshell_access(const char *name, int mode)
{
  int nRet = -1;
  uint32_t v_attr;

  v_attr = SFGetAttrEx(name);
  if (v_attr == FILE_ATTR_INVALID)
    goto func_end;

  if (mode==X_OK) //                测试执行许可权
    goto func_end;

  if (mode==F_OK) //                 测试文件是否存在
  if (IsDirectoryAttribute(v_attr))
    goto func_end;

  nRet = 0;

func_end:
  return nRet;
}

int fsshell_stat(char *pathname,struct stat *buf)
{
  int nRet = ENOENT;
  int fd;
  uint32_t vFileAttr;
  
  buf->st_mode = 0;
  vFileAttr = SFGetAttrEx(pathname);
  if (vFileAttr!=FILE_ATTR_INVALID) {
    if (IsDirectoryAttribute(vFileAttr)) {
      fd = SFOpenAsDir(pathname);
    } else {
      fd = SFOpen(pathname);
    }
    
    if (IsValidfd(fd)) {
        nRet = fsshell_fstat(fd, buf);
        SFClose(fd);
    }
  }
  return nRet;
}

int fsshell_fstat(int fd,struct stat *buf)
{
  int nRet = EBADF;
  int64_t nSize=0;
  uint32_t vFileAttr;
  time_t v_time; 
  struct tm *v_ptm;

  buf->st_mode = 0;
  vFileAttr = SFGetAttr(fd);
  if (vFileAttr!=FILE_ATTR_INVALID) {
    if (IsFileAttribute(vFileAttr)) {
      buf->st_mode = buf->st_mode | S_IFREG;
    }
    if (IsDirectoryAttribute(vFileAttr)) {
      buf->st_mode = buf->st_mode | S_IFDIR;
    }

    buf->st_mode = buf->st_mode | S_IRUSR | S_IWUSR |
      S_IRGRP | S_IWGRP |
      S_IROTH | S_IWOTH;


    nSize = SFGetSize(fd);
    buf->st_size = (off_t)nSize;


    // TODO -- 使用SFGetTime()获取实际文件时间来转换
    time(&v_time); 
    v_ptm = gmtime(&v_time);

    buf->st_atime = v_time;
    if (v_ptm->tm_mday > 0) 
      v_ptm->tm_mday = v_ptm->tm_mday -1;
    else if (v_ptm->tm_hour > 0)
      v_ptm->tm_mday = v_ptm->tm_hour -1;
    else if (v_ptm->tm_min > 0)
      v_ptm->tm_mday = v_ptm->tm_min -1;
    buf->st_mtime = mktime(v_ptm);
    if (v_ptm->tm_mday > 0) 
      v_ptm->tm_mday = v_ptm->tm_mday -1;
    else if (v_ptm->tm_hour > 0)
      v_ptm->tm_mday = v_ptm->tm_hour -1;
    else if (v_ptm->tm_min > 0)
      v_ptm->tm_mday = v_ptm->tm_min -1;
    buf->st_ctime = mktime(v_ptm);

#ifdef __FS_HAS_STAT_BLOCK
    buf->st_blksize= 512;
    buf->st_blocks = buf->st_size / 512;
    if ((buf->st_size % 512) > 0)
      buf->st_blocks = buf->st_blocks + 1;
#endif
    nRet = 0;
  }

  return nRet;
}

int fsshell_lstat(char *pathname,struct stat *buf)
{
  return fsshell_stat(pathname, buf);
}

#if __FS_HAS_LARGE_FILE_STAT
int fsshell_stat64(char* pathname, struct stat64 *buf)
{
    int nRet = ENOENT;
    int fd;
    uint32_t vFileAttr;

    buf->st_mode = 0;
    vFileAttr = SFGetAttrEx(pathname);
    if (vFileAttr != FILE_ATTR_INVALID) {
        if (IsDirectoryAttribute(vFileAttr)) {
            fd = SFOpenAsDir(pathname);
        }
        else {
            fd = SFOpen(pathname);
        }

        if (IsValidfd(fd)) {
            nRet = fsshell_fstat64(fd, buf);
            SFClose(fd);
        }
    }
    return nRet;
}
#endif

#if __FS_HAS_LARGE_FILE_STAT
int fsshell_fstat64(int fd, struct stat64 *buf)
{
    int nRet = EBADF;
    int64_t nSize = 0;
    uint32_t vFileAttr;
    time_t v_time;
    struct tm* v_ptm;

    buf->st_mode = 0;
    vFileAttr = SFGetAttr(fd);
    if (vFileAttr != FILE_ATTR_INVALID) {
        if (IsFileAttribute(vFileAttr)) {
            buf->st_mode = buf->st_mode | S_IFREG;
        }
        if (IsDirectoryAttribute(vFileAttr)) {
            buf->st_mode = buf->st_mode | S_IFDIR;
        }

        buf->st_mode = buf->st_mode | S_IRUSR | S_IWUSR |
            S_IRGRP | S_IWGRP |
            S_IROTH | S_IWOTH;


        nSize = SFGetSize(fd);
        buf->st_size = (off64_t)nSize;


        // TODO -- 使用SFGetTime()获取实际文件时间来转换
        time(&v_time);
        v_ptm = gmtime(&v_time);

        buf->st_atime = v_time;
        if (v_ptm->tm_mday > 0)
            v_ptm->tm_mday = v_ptm->tm_mday - 1;
        else if (v_ptm->tm_hour > 0)
            v_ptm->tm_mday = v_ptm->tm_hour - 1;
        else if (v_ptm->tm_min > 0)
            v_ptm->tm_mday = v_ptm->tm_min - 1;
        buf->st_mtime = mktime(v_ptm);
        if (v_ptm->tm_mday > 0)
            v_ptm->tm_mday = v_ptm->tm_mday - 1;
        else if (v_ptm->tm_hour > 0)
            v_ptm->tm_mday = v_ptm->tm_hour - 1;
        else if (v_ptm->tm_min > 0)
            v_ptm->tm_mday = v_ptm->tm_min - 1;
        buf->st_ctime = mktime(v_ptm);

#ifdef __FS_HAS_STAT_BLOCK
        buf->st_blksize = 512;
        buf->st_blocks = buf->st_size / 512;
        if ((buf->st_size % 512) > 0)
            buf->st_blocks = buf->st_blocks + 1;
#endif
        nRet = 0;
    }

    return nRet;
}
#endif

#if __FS_HAS_LARGE_FILE_STAT
int fsshell_lstat64(char* pathname, struct stat64 *buf)
{
    return fsshell_stat64(pathname, buf);
}
#endif

int fsshell_truncate(const char *pathname, off_t length)
{
  int nRet = -1;
  int fd = SFOpen(pathname); 

  if (IsValidfd(fd)) {
    nRet = fsshell_ftruncate(fd, length);
    SFClose(fd);
  } else {
    errno = EIO;
  }
  return nRet;
}
 
int fsshell_ftruncate(int filedes, off_t length)
{
  int nRet = -1;

  if ( SFSetSize(filedes, (int64_t)length)!=0 ) {
    errno = EACCES;
    goto func_end;
  }
    
  nRet = 0;

func_end:
  return nRet;
}

int fsshell_truncate64(const char* pathname, off64_t length)
{
    int nRet = -1;
    int fd = SFOpen(pathname);

    if (IsValidfd(fd)) {
        nRet = fsshell_ftruncate64(fd, length);
        SFClose(fd);
    }
    else {
        errno = EIO;
    }
    return nRet;
}

int fsshell_ftruncate64(int filedes, off64_t length)
{
    int nRet = -1;

    if (SFSetSize(filedes, (int64_t)length) != 0) {
        errno = EACCES;
        goto func_end;
    }

    nRet = 0;

func_end:
    return nRet;
}

int fsshell_rename(const char *oldname, const char *newwname)
{
  int nRet = -1;
  uint32_t vFileAttr;

  vFileAttr = SFGetAttrEx(newwname);
  if (IsDirectoryAttribute(vFileAttr)) {
    errno = EISDIR;
    goto func_end;
  }

  if (IsFileAttribute(vFileAttr)) {
    if (SFDelete(newwname)!=0) {
      errno = EACCES;
      goto func_end;
    }
  }

  if ( SFRename(oldname, newwname)!=0 ){
    errno = EINVAL;
    goto func_end;
  }


  nRet = 0;

func_end:
  return nRet;
}

int fsshell_unlink(const char *pathname)
{
  int nRet = -1;
  uint32_t vFileAttr;

  vFileAttr = SFGetAttrEx(pathname);
  if (IsDirectoryAttribute(vFileAttr)) {
    errno = EISDIR;
    goto func_end;
  }

  if (IsFileAttribute(vFileAttr)) {
    if (SFDelete(pathname)!=0) {
      errno = EIO;
      goto func_end;
    }
    nRet = 0;
  } 
  else {
    errno = EINVAL;
    goto func_end;
  }

func_end:
  return nRet;
}

int fsshell_remove(const char *pathname)
{
  int nRet = -1;
  uint32_t vFileAttr;

  vFileAttr = SFGetAttrEx(pathname);
  if (IsDirectoryAttribute(vFileAttr)) {
    nRet = fsshell_rmdir(pathname);
    goto func_end;
  }

  if (IsFileAttribute(vFileAttr)) {
    nRet = fsshell_unlink(pathname);
    goto func_end;
  }

  errno = EINVAL;

func_end:
  return nRet;
}

int fsshell_mkdir(const char *pathname,mode_t mode)
{
  int nRet = -1;
  uint32_t vFileAttr;

  vFileAttr = SFGetAttrEx(pathname);
  if (vFileAttr != FILE_ATTR_INVALID) {
    errno = EEXIST;
    goto func_end;
  }

  if (SFNewDir(pathname, mode)!=0) {
    errno = EINVAL;
    goto func_end;
  }

  nRet = 0;
func_end:
  return nRet;
}


int fsshell_rmdir(const char *pathname)
{
  int nRet = -1;
  uint32_t vFileAttr;

  vFileAttr = SFGetAttrEx(pathname);
  if (!IsDirectoryAttribute(vFileAttr)) {
    errno = EINVAL;
    goto func_end;
  }

  if (SFRemoveDir(pathname)!=0) {
    errno = EINVAL;
    goto func_end;
  }

  nRet = 0;
func_end:
  return nRet;
}


//**********************************C directory api**********************
static const char * szDirHead = "<0>";
static const char * szFileHead = "<1>";
static const char * szHeadNameSeparator = "<=>";
static const char * szItemSeparator = "<item>";

FS_DIR * fsshell_opendir(const char *pathname) 
{
  FS_DIR * m_dir = NULL;
  char* szFileList=NULL;
  int32_t nCount=0;
  int32_t nRet = -1;
  uint32_t vFileAttr;

  ///printf("fsshell_opendir SFGetAttrEx ...\n"); 
  vFileAttr = SFGetAttrEx(pathname);
  //printf("fsshell_opendir vFileAttr=%08x \n", vFileAttr); 

  if (!IsDirectoryAttribute(vFileAttr)) {
    errno = EINVAL;
    goto func_end;
  }

  //printf("fsshell_opendir SFSetFileListSeparators ...\n"); 
  // 设置获取文件列表的分隔符  
  SFSetFileListSeparators(szDirHead, szFileHead, szHeadNameSeparator, szItemSeparator);

  //printf("fsshell_opendir 0 \n");
  nRet = SFGetFileListEx(pathname, &szFileList, &nCount);
  
  //printf("fsshell_opendir 0 nRet=%d nCount=%d\n", nRet, nCount);
  if (SFGetLastError()==600) { //no more files
    nCount = 0;
  } else {
    if ((nRet!=0)||(nCount<0)) {
      errno = EIO;
      goto func_end;
    }
  }
  
  //printf("fsshell_opendir SFGetFileListEx nCount=%d \n", nCount); 

  m_dir = (FS_DIR *)malloc(sizeof(FS_DIR));
  memset(m_dir, 0x00, sizeof(FS_DIR));

  m_dir->offset = 0;
  m_dir->m_first = NULL;

  strcpy(&m_dir->name[0], pathname);

  if (nCount>0) {
    nCount = (int32_t)strlen(szFileList);
    m_dir->files = malloc(nCount+1);
    memset(m_dir->files, 0x00, nCount+1);
    strcpy(m_dir->files, szFileList);
  } else {
    m_dir->files = NULL;
  }

  if (szFileList != NULL) free(szFileList);

  //printf("fsshell_opendir 1 \n");

func_end:
  return m_dir;
}

struct dirent * fsshell_readdir(FS_DIR *dir) 
{
  FS_DIR_ENT * m_dir_ent_cur=NULL;
  FS_DIR_ENT * m_dir_ent_next=NULL;
  
  off_t off_cur = 0;
  uint16_t n_len = 0;
  
  FS_DIR_ENT * m_dir_ent = NULL;
  struct dirent * m_ent = NULL;
  char* s_files_tmp = NULL;
  char* s_files = dir->files;

  //printf("fsshell_readdir 0 \n");

  if (s_files==NULL || dir->offset < 0) {
    goto func_end;
  }

  //printf("fsshell_readdir 0 dir->offset=%d \n", (int)dir->offset);
  s_files = s_files + dir->offset;

  //printf("fsshell_readdir 0 char=%c \n", *s_files);

  // goto next file
  //if (*s_files == ';')
  if (strStartWiths(s_files, szItemSeparator))  
    s_files = s_files + strlen(szItemSeparator);//+1;

  // change offset to file name head
  if (dir->offset > 0) {
    while (s_files > dir->files) {
      s_files = s_files -1;
      //if (*s_files == ';' || *s_files == 0x00) 
      if (strStartWiths(s_files, szItemSeparator) || *s_files == 0x00) 
        break;
    }
  }
  while (strStartWiths(s_files, szItemSeparator)) //(*s_files == ';')
    s_files = s_files + strlen(szItemSeparator);//+1;

  if (*s_files == 0x00) {
    goto func_end;
  }

  //printf("fsshell_readdir 1 \n");

  off_cur = (off_t)(s_files - dir->files);

  //printf("fsshell_readdir 1 off_cur=%d \n", (int)off_cur);

  // search in cache list
  m_dir_ent_cur = dir->m_first;
  if (m_dir_ent_cur != NULL) {
    if (m_dir_ent_cur->d_ent.d_off == off_cur) {
      m_ent = &m_dir_ent_cur->d_ent;
      goto func_end;
    }
    
    m_dir_ent_next = (FS_DIR_ENT *)m_dir_ent_cur->m_next;
    while (m_dir_ent_next != NULL) {
      m_dir_ent_cur = m_dir_ent_next;
      m_dir_ent_next = (FS_DIR_ENT *)m_dir_ent_cur->m_next; 
      if (m_dir_ent_cur->d_ent.d_off == off_cur) {
        m_ent = &m_dir_ent_cur->d_ent;
        goto func_end;
      }
    }
  }

  //printf("fsshell_readdir 2 \n");

  // ********* read new ent ***************
  m_dir_ent = (FS_DIR_ENT *)malloc(sizeof(FS_DIR_ENT));
  memset(m_dir_ent, 0x00, sizeof(FS_DIR_ENT));

  m_dir_ent->m_next = NULL;
  
  if (strStartWiths(s_files, szDirHead)) { //*s_files=='0') {
    m_dir_ent->d_ent.d_type = DT_DIR;
    s_files = s_files + strlen(szDirHead);//+1;
  }
  else if (strStartWiths(s_files, szFileHead)) {//*s_files=='1') {
    m_dir_ent->d_ent.d_type = DT_REG;
    s_files = s_files + strlen(szFileHead);//1;
  }

  if (strStartWiths(s_files, szHeadNameSeparator)) //(*s_files=='=')
    s_files = s_files + strlen(szHeadNameSeparator); //+1;
  
  m_dir_ent->d_ent.d_ino = 0;

  //printf("fsshell_readdir 3 \n");
  // count length
  s_files_tmp = s_files;
  n_len = 0;
  while (1) {
    if (s_files_tmp == NULL || *s_files_tmp == 0x00 ) 
      break;

    if (n_len<NAME_MAX && strStartWiths(s_files_tmp, szItemSeparator)==0)//*s_files_tmp != ';')
      m_dir_ent->d_ent.d_name[n_len] = *s_files_tmp;

    n_len = n_len + 1;
    if (strStartWiths(s_files_tmp, szItemSeparator))//(*s_files_tmp == ';' ) 
    {
      n_len = n_len - 1;
      break;
    }

    s_files_tmp = s_files_tmp + 1;
  }

  //if (n_len>1)
    m_dir_ent->d_ent.d_reclen = n_len;// -1;
  m_dir_ent->d_ent.d_off = off_cur;// + n_len;

  //printf("fsshell_readdir 4 m_dir_ent->d_ent.d_off=%d \n", (int)m_dir_ent->d_ent.d_off);

  // update cache list
  if (dir->m_first == NULL)
    dir->m_first = m_dir_ent;
   
  if (dir->m_last != NULL) 
     dir->m_last->m_next = m_dir_ent;

  dir->m_last = m_dir_ent;
  
  // return
  // dir->offset = m_dir_ent->d_ent.d_off + 1;
  dir->offset = m_dir_ent->d_ent.d_off +n_len;
  if (strStartWiths(s_files_tmp, szItemSeparator))
    dir->offset = dir->offset+(off_t)strlen(szItemSeparator);
  //printf("fsshell_readdir 5 dir->offset=%d \n", (int)dir->offset);

  m_ent = &m_dir_ent->d_ent;

func_end:
  return m_ent;
}

void fsshell_rewinddir(FS_DIR *dir)
{
  dir->offset =0;
}

void fsshell_seekdir(FS_DIR * dir,off_t offset) 
{
  dir->offset = offset;
}

off_t fsshell_telldir(FS_DIR *dir) 
{
  return dir->offset;
}

int fsshell_closedir(FS_DIR *dir)
{
  FS_DIR_ENT * m_dir_ent=NULL;
  FS_DIR_ENT * m_dir_ent_next=NULL;
  
  m_dir_ent = dir->m_first;
  if (m_dir_ent != NULL) {
    m_dir_ent_next = m_dir_ent->m_next;
    while (m_dir_ent_next != NULL) {
      free(m_dir_ent);
      m_dir_ent = m_dir_ent_next;
      m_dir_ent_next = m_dir_ent->m_next; 
    }
    free(m_dir_ent);
  }
  
  if (dir->files != NULL)
    free(dir->files);
  free(dir);

  return 0;
}

//************************ simulate C file-api **************************

FS_FILE * fsshell_fopen(const char *path, const char *mode)
{
  int fd = -1;
  FS_FILE * m_file = NULL;
/*标志	含义
r, rb	以只读方式打开
w, wb	以只写方式打开。如果文件不存在，则创建该文件，否则文件被截断
a, ab	以追加方式打开。如果文件不存在，则创建该文件
r+, r+b, rb+	以读写方式打开
w+, w+b, wb+	以读写方式打开。如果文件不存在时，创建新文件，否则文件被截断
a+, a+b, ab+	以读和追加方式打开。如果文件不存在，创建新文件  
*/
  if (strcmp("r", mode)==0 || strcmp("rb", mode)==0) {
    fd = fsshell_open(path, O_RDONLY);
  }
  else if (strcmp("w", mode)==0 || strcmp("wb", mode)==0) {
    fd = fsshell_open(path, O_WRONLY | O_CREAT | O_TRUNC);
  }
  else if (strcmp("a", mode)==0 || strcmp("ab", mode)==0) {
    fd = fsshell_open(path, O_WRONLY | O_CREAT | O_APPEND);
  }
  else if (strcmp("r+", mode)==0 || strcmp("r+b", mode)==0 || strcmp("rb+", mode)==0) {
    fd = fsshell_open(path, O_RDWR);
  }
  else if (strcmp("w+", mode)==0 || strcmp("w+b", mode)==0 || strcmp("wb+", mode)==0) {
    fd = fsshell_open(path, O_RDWR | O_CREAT | O_TRUNC);
  }
  else if (strcmp("a+", mode)==0 || strcmp("a+b", mode)==0 || strcmp("ab+", mode)==0) {
    fd = fsshell_open(path, O_RDWR | O_CREAT | O_APPEND);
  }

  if ( ! IsValidfd(fd) ) {
    goto func_end;
  }
  
  m_file = (FS_FILE *)malloc(sizeof(FS_FILE));
  memset(m_file, 0x00, sizeof(FS_FILE));
  strcpy(&m_file->name[0], path);

  m_file->fd = fd;

func_end:
  return m_file;
}

FS_FILE * fsshell_fdopen(int fd,const char * mode)
{
  FS_FILE * m_file = (FS_FILE *)malloc(sizeof(FS_FILE));

  memset(m_file, 0x00, sizeof(FS_FILE));
  m_file->fd = fd;

  return m_file;
}

FS_FILE * fsshell_freopen(const char * path, const char * mode, FS_FILE * stream)
{
  FS_FILE * m_file = NULL;
  int nRet;

  if (IsValidfd(stream->fd)) {
    if ( stream->buffer_need_write ) {
      nRet = (int)fsshell_write(stream->fd, (const void *)stream->buffer_data, (size_t)stream->buffer_len);
      if (nRet < 0) {
        stream->error = EIO;
        errno = stream->error;
        goto func_end;
      }
    }
    stream->buffer_len = 0;
    stream->buffer_need_write = 0;
    fsshell_close(stream->fd);
  }

  memset(stream, 0x00, sizeof(FS_FILE));

  strcpy(&stream->name[0], path);
  
  m_file = fsshell_fopen(path, mode);
  if (m_file != NULL) {
    memcpy(stream, m_file, sizeof(FS_FILE));
    free(m_file);
    m_file = stream;
  }
  
func_end:
  return m_file;
}

int fsshell_fgetc(FS_FILE *stream)
{
  int nRet = EOF;
  char c;
  ssize_t n_len;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (fsshell_fflush(stream)==0) {
    n_len = fsshell_read(stream->fd, &c, 1);
    if (n_len==1)
      nRet = (int)c;
  }

func_end:
  return nRet;
}

int fsshell_fputc(int c, FS_FILE *stream)
{
  int nRet = EOF;
  char v_char;
  ssize_t n_len;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (fsshell_fflush(stream)==0) {
    v_char = (char)c;
    n_len = fsshell_write(stream->fd, &v_char, 1);
    if (n_len==1)
      nRet = (int)c;
  }

func_end:
  return nRet;
}

char* fsshell_fgets(char *s, int n, FS_FILE *stream)
{
  char* v_str = NULL;
  char* v_buf;
  int i = 0;
  int n_len_read = 0;
  int n_len = n-1;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (n_len<=0) {
    errno = EINVAL;
  }
  else if (fsshell_fflush(stream)==0) {
    v_buf = (char*) malloc(n_len+1);
    memset(v_buf, 0x00, n_len+1);
    n_len_read = (int)fsshell_read(stream->fd, v_buf, n_len);
    if (n_len_read>0) {
      // find /n /r
      for (i=0; i<n_len_read; i++){
        if (v_buf[i]==10) {
          //pull back file pointer
          fsshell_lseek64(stream->fd, (off64_t)((i+1)-n_len_read), SEEK_CUR);
          break;
        }
        if (v_buf[i]==0x00) {
          break;
        }
        s[i] = v_buf[i];
      }
      s[n_len] = 0x00;
    }
    free(v_buf);
    v_str = s;
  }

func_end:
  return v_str;
}

int fsshell_fputs(const char *s, FS_FILE *stream)
{
  int nRet = EOF;
  int n_len = (int)strlen(s);

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }
  if (n_len<=0) {
    errno = EINVAL;
  }
  else if (fsshell_fflush(stream)==0) {
    n_len = (int)fsshell_write(stream->fd, s, n_len);
    if (n_len>0)
      nRet = n_len;
  }

func_end:
  return nRet;
}

int fsshell_fprintf(FS_FILE *stream, const char *format, ...)
{
  va_list ap;
  char* s_buf;
  int n_len = 0;
  int nRet = -1;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {

    va_start(ap, format);
  
    n_len = (int)strlen(format) * 2 + 256;
    s_buf = (char *)malloc(n_len);

    vsprintf(s_buf, format, ap);
    n_len = (int)strlen(s_buf);
    if (n_len>0) {
      nRet = (int)fsshell_write(stream->fd, s_buf, (size_t)n_len);
    }
    else
      nRet = 0;

    free(s_buf);

    va_end(ap);
  }

func_end:
  return nRet;
}

int fsshell_fscanf (FS_FILE *stream, const char *format, ...)
{
  // TO-DO
  // count args length
  // read buffer from file
  // vsscanf(buffer, format, va_list)
  return -1;
}

size_t fsshell_fread(void *ptr, size_t size, size_t n, FS_FILE *stream)
{
  size_t nRet = 0;
  int n_len_read = 0;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (size<=0 || n<=0) {
    errno = EINVAL;
  }
  else if (fsshell_fflush(stream)==0) {
    while(nRet < n) {
      n_len_read = (int)fsshell_read(stream->fd, ptr, size);
      if (n_len_read < (int)size) {
        break;
      }
	  #if defined(__MATLAB__)
	  #if defined( _MSC_VER )
      (unsigned char *)ptr = (unsigned char *)ptr+n_len_read;
	  #else
	  ptr = ptr+n_len_read;
	  #endif
	  #else
	  #if defined( _WIN32 )
      (unsigned char *)ptr = (unsigned char *)ptr+n_len_read;
	  #else
	  ptr = ptr+n_len_read;
	  #endif
	  #endif
      nRet++;
    }
  }

func_end:
  return nRet;
}

size_t fsshell_fwrite (const void *ptr, size_t size, size_t n, FS_FILE *stream)
{
  size_t nRet = 0;
  int n_len_write = 0;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (size<=0 || n<=0) {
    errno = EINVAL;
  }
  else if (fsshell_fflush(stream)==0) {
    while(nRet < n) {
      n_len_write = (int)fsshell_write(stream->fd, ptr, size);
      if (n_len_write < (int)size) {
        break;
      }
	  #if defined(__MATLAB__)
	  #if defined( _MSC_VER )
      (unsigned char *)ptr = (unsigned char *)ptr+n_len_write;
	  #else
	  ptr = ptr+n_len_write;
	  #endif
	  #else
	  #if defined( _WIN32 )
      (unsigned char *)ptr = (unsigned char *)ptr+n_len_write;
	  #else
	  ptr = ptr+n_len_write;
	  #endif
	  #endif
      nRet++;
    }
  }

func_end:
  return nRet;
}


int fsshell_feof(FS_FILE * stream)
{
  int nRet = 0;
  int64_t nSize = 0;
  off64_t nPos = (off64_t)-1;
  if (stream->error==EOF) {
    nRet = 1;
    goto func_end;
  }

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if (fsshell_fflush(stream)==0) {
    nPos = fsshell_lseek64(stream->fd, (off64_t)0, SEEK_CUR);
    nSize = SFGetSize(stream->fd); 
    if ((off64_t)nPos==(off64_t)nSize) {
      stream->error = EOF;
      nRet = 1;
    }
  }
func_end:
  return (long)nRet;
}

int fsshell_ferror(FS_FILE * stream) 
{
  return stream->error;
}

int fsshell_fgetpos(FS_FILE *stream, fpos_t *pos)
{
  int nRet = EBADF;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    #ifdef __FS_HAS_FPOS_STRUCT
    pos->__pos = fsshell_lseek64(stream->fd, (off64_t)0, SEEK_CUR);
    #else
    *pos = (fpos_t)fsshell_lseek64(stream->fd, (off64_t)0, SEEK_CUR);
    #endif
  }

func_end:
  return nRet;
}


int fsshell_fsetpos(FS_FILE *stream, const fpos_t *pos)
{
  int nRet = EBADF;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    #ifdef __FS_HAS_FPOS_STRUCT
    if (fsshell_lseek64(stream->fd, (off64_t)pos->__pos, SEEK_SET) == FILE_POINTER_INVALID) 
    #else
    if (fsshell_lseek64(stream->fd, (off64_t)pos, SEEK_SET) == FILE_POINTER_INVALID) 
    #endif  
    {
      stream->error = EIO;
      errno = stream->error;
      nRet = stream->error;
    }
  }

func_end:
  return nRet;
}

int fsshell_fseek(FS_FILE *stream, long offset, int whence)
{
  int nRet = -1;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    fsshell_lseek64(stream->fd, (off64_t)offset, whence);
  }

func_end:
  return nRet;
}

int fsshell_fseek64(FS_FILE* stream, long long offset, int whence)
{
    int nRet = -1;

    if (!IsValidfd(stream->fd)) {
        stream->error = EBADF;
        errno = stream->error;
        goto func_end;
    }

    nRet = fsshell_fflush(stream);
    if (nRet == 0) {
        fsshell_lseek64(stream->fd, (off64_t)offset, whence);
    }

func_end:
    return nRet;
}

long fsshell_ftell(FS_FILE * stream)
{
  int nRet;
  off64_t nPos = (off64_t)-1;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    nPos = fsshell_lseek64(stream->fd, (off64_t)0, SEEK_CUR);
  }
func_end:
  return (long)nPos;
}

long long fsshell_ftell64(FS_FILE* stream)
{
    int nRet;
    off64_t nPos = (off64_t)-1;

    if (!IsValidfd(stream->fd)) {
        stream->error = EBADF;
        errno = stream->error;
        goto func_end;
    }

    nRet = fsshell_fflush(stream);
    if (nRet == 0) {
        nPos = fsshell_lseek64(stream->fd, (off64_t)0, SEEK_CUR);
    }
func_end:
    return (long long)nPos;
}

void fsshell_rewind(FS_FILE * stream) 
{  
  int nRet;

  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }
  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    if (fsshell_lseek(stream->fd, 0, SEEK_SET) == FILE_POINTER_INVALID) {
      stream->error = EIO;
      errno = stream->error;
    }
  }
func_end:
  return ;
}

int fsshell_fflush(FS_FILE *stream)
{
  int nRet=EBADF;
  
  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  if ( stream->buffer_need_write && stream->buffer_pos>0 ) { // write buffer
    nRet = (int)fsshell_write(stream->fd, (const void *)stream->buffer_data, (size_t)stream->buffer_pos);
    if (nRet < 0) {
      stream->error = EIO;
      errno = stream->error;
      goto func_end;
    }
  } else if ( stream->buffer_len >0 
              && stream->buffer_pos > 0 
                && stream->buffer_len > stream->buffer_pos) { 
    // to flush read buffer, pull back file pointer
    fsshell_lseek64(stream->fd, (off64_t)(stream->buffer_pos-stream->buffer_len), SEEK_CUR);
  }

  stream->buffer_pos = 0;
  stream->buffer_need_write = 0;
  nRet = 0;

func_end:
  return nRet;
}

int fsshell_fclose (FS_FILE *stream)
{
  int nRet=EBADF;
  
  if (!IsValidfd(stream->fd)) {
    stream->error = EBADF;
    errno = stream->error;
    goto func_end;
  }

  nRet = fsshell_fflush(stream);
  if (nRet==0) {
    nRet = fsshell_close(stream->fd);
    if (nRet==0) 
      free(stream);
    else {
      stream->error = EIO;
      errno = stream->error;
    }
  }

func_end:
  return nRet;
}

int fsshell_fileno(FS_FILE * stream)
{
  if (!IsValidfd(stream->fd))
    return -1;
  else
    return stream->fd;
}

int fsshell_getc(FS_FILE * stream)
{
  return fsshell_fgetc(stream);
}

int fsshell_putc(int c,FS_FILE * stream)
{
  return fsshell_fputc(c, stream);
}

void fsshell_clearerr(FS_FILE * stream)
{
  stream->error = 0;
}

